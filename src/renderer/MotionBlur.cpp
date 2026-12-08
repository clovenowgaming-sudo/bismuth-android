// Motion blur (Android): frame blending / trails.
//
// After the game has drawn a frame, the previous (already blended) frame is drawn over it
// with alpha = strength, and the result is copied into the history texture for the next frame:
//     out = current * (1 - strength) + history * strength
// It works with and without Bismuth rendering since it only looks at the finished frame.
// This costs one fullscreen draw and one fullscreen copy per frame.

#include <Geode/Geode.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include "Shader.hpp"
#include <algorithm>

using namespace geode::prelude;

#ifdef GEODE_IS_ANDROID

namespace {

struct MotionBlurState {
    u32 historyTexture = 0;
    i32 width = 0;
    i32 height = 0;
    bool historyValid = false;
    bool wasActive = false;
    bool shaderFailed = false;
    bool loggedFirstUse = false;
    UPtr<Shader> shader = nullptr;

    void destroyTexture() {
        if (historyTexture)
            glDeleteTextures(1, &historyTexture);
        historyTexture = 0;
        historyValid = false;
        width = height = 0;
    }

    void createTexture(i32 w, i32 h) {
        destroyTexture();
        glGenTextures(1, &historyTexture);
        glBindTexture(GL_TEXTURE_2D, historyTexture);
        // RGB: a texture can only be filled from a framebuffer with at least as many channels
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        width = w;
        height = h;
        historyValid = false;
    }
};

MotionBlurState state;

bool isMotionBlurActive() {
    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("motion_blur"))
        return false;
    if (mod->getSettingValue<bool>("motion_blur_gameplay_only") && !PlayLayer::get())
        return false;
    return true;
}

void applyMotionBlurImpl() {
    if (!isMotionBlurActive()) {
        // forget the history so there is no ghost frame when it turns back on
        state.historyValid = false;
        state.wasActive = false;
        return;
    }

    // Android destroys the GL context when the app goes to the background; the old texture and shader are gone then
    if (state.historyTexture && !glIsTexture(state.historyTexture)) {
        state.historyTexture = 0;
        state.historyValid = false;
        state.width = state.height = 0;
        state.shader = nullptr;
    }

    if (state.shaderFailed)
        return;

    if (!state.shader) {
        state.shader = Shader::create("fullscreen.vert", "motionBlur.frag");
        if (!state.shader) {
            state.shaderFailed = true;
            log::error("Motion blur shader failed to load, motion blur stays off");
            return;
        }
    }

    float strength = (float)Mod::get()->getSettingValue<double>("motion_blur_strength");
    strength = std::clamp(strength, 0.0f, 0.95f);

    i32 viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    i32 w = viewport[2], h = viewport[3];
    if (w <= 0 || h <= 0)
        return;

    // GL state this touches (cocos caches some of it, see ccGLInvalidateStateCache below)
    i32 prevFramebuffer, prevActiveTexture;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFramebuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTexture);
    bool depthWasOn = glIsEnabled(GL_DEPTH_TEST);
    bool scissorWasOn = glIsEnabled(GL_SCISSOR_TEST);
    bool cullWasOn = glIsEnabled(GL_CULL_FACE);
    storeVAO();

    if (w != state.width || h != state.height)
        state.createTexture(w, h);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);

    glActiveTexture(GL_TEXTURE0);

    if (state.historyValid && state.wasActive && strength > 0.0f) {
        auto& shader = state.shader;
        shader->use();
        shader->setTexture(shader->location("u_historyFrame"), 0, state.historyTexture);
        shader->setFloat("u_strength", strength);
        cocos2d::ccGLBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawFullscreenQuad();
    }

    // The blended frame becomes the history of the next one
    glBindTexture(GL_TEXTURE_2D, state.historyTexture);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, viewport[0], viewport[1], w, h);
    state.historyValid = true;
    state.wasActive = true;

    if (!state.loggedFirstUse) {
        state.loggedFirstUse = true;
        log::info("Motion blur active ({}x{}, strength {})", w, h, strength);
    }

    if (depthWasOn) glEnable(GL_DEPTH_TEST);
    if (scissorWasOn) glEnable(GL_SCISSOR_TEST);
    if (cullWasOn) glEnable(GL_CULL_FACE);
    glActiveTexture(prevActiveTexture);
    restoreVAO();

    // cocos remembers the bound program, texture and blend function; we changed them behind its back
    cocos2d::ccGLInvalidateStateCache();
}

} // namespace

// Called from the CCDisplayLinkDirector::mainLoop hook (hooks.cpp) once the game has drawn the frame.
// GD on Android swaps buffers after the draw callback returns, so whatever is drawn here
// still ends up in the frame being shown.
void applyMotionBlur() {
    applyMotionBlurImpl();
}

#else

void applyMotionBlur() {}

#endif // GEODE_IS_ANDROID
