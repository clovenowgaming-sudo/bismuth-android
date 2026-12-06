#define GLAD_API_CALL
#include "gl.hpp"

#include <Geode/Geode.hpp>
#include <cstdio>
#include <cstring>

#include "common.hpp"

using namespace geode::prelude;

static bool loaded = false;

bool hasLoadedNewerOpenGLFunctions() {
    return loaded;
}

static int storedVAO;

void storeVAO() {
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &storedVAO);
}

void restoreVAO() {
    glBindVertexArray(storedVAO);
}

#ifdef GEODE_IS_ANDROID

/////////////////////////////////////////////
////////////////// ANDROID //////////////////
/////////////////////////////////////////////

#include <EGL/egl.h>

// What the culling compute shader and the drawing vertex shader need
// (counted from resources/shaders/*, see the SSBO bindings in shared.h)
static constexpr GLint REQUIRED_COMPUTE_STORAGE_BLOCKS = 14;
static constexpr GLint REQUIRED_VERTEX_STORAGE_BLOCKS  = 5;
static constexpr GLint REQUIRED_STORAGE_BUFFER_BINDINGS = 16; // bindings 0 - 15

static void* getProc(const char* name) {
    return (void*)eglGetProcAddress(name);
}

void loadNewerOpenGLFunctions() {
    glDispatchCompute = (BismuthPFN_DispatchCompute)getProc("glDispatchCompute");
    glMemoryBarrier = (BismuthPFN_MemoryBarrier)getProc("glMemoryBarrier");
    glDrawArraysIndirect = (BismuthPFN_DrawArraysIndirect)getProc("glDrawArraysIndirect");
    bismuth_glMultiDrawArraysIndirectEXT = (BismuthPFN_MultiDrawArraysIndirect)getProc("glMultiDrawArraysIndirectEXT");
    glBindBufferBase = (BismuthPFN_BindBufferBase)getProc("glBindBufferBase");
    glBindBufferRange = (BismuthPFN_BindBufferRange)getProc("glBindBufferRange");
    glUniform1ui = (BismuthPFN_Uniform1ui)getProc("glUniform1ui");
    bismuth_glMapBufferRange = (BismuthPFN_MapBufferRange)getProc("glMapBufferRange");
    bismuth_glUnmapBufferCore = (BismuthPFN_UnmapBuffer)getProc("glUnmapBuffer");

    // Core on ES 3.0+, otherwise the OES extension
    auto gen = getProc("glGenVertexArrays");
    auto bind = getProc("glBindVertexArray");
    auto del = getProc("glDeleteVertexArrays");

    if (!gen)  gen  = getProc("glGenVertexArraysOES");
    if (!bind) bind = getProc("glBindVertexArrayOES");
    if (!del)  del  = getProc("glDeleteVertexArraysOES");

    bismuth_glGenVertexArrays = (BismuthPFN_GenVertexArrays)gen;
    bismuth_glBindVertexArray = (BismuthPFN_BindVertexArray)bind;
    bismuth_glDeleteVertexArrays = (BismuthPFN_DeleteVertexArrays)del;

    loaded = true;
}

static bool hasExtension(const char* name) {
    const char* all = (const char*)glGetString(GL_EXTENSIONS);
    if (!all)
        return false;

    size_t len = strlen(name);
    const char* p = all;
    while ((p = strstr(p, name)) != nullptr) {
        bool startOk = (p == all) || (p[-1] == ' ');
        bool endOk = (p[len] == ' ') || (p[len] == '\0');
        if (startOk && endOk)
            return true;
        p += len;
    }
    return false;
}

struct GraphicsApiInfo {
    bool evaluated = false;
    bool supported = false;
    bool nativeMultiDraw = false;
    std::string reason;
};

static GraphicsApiInfo apiInfo;

static void evaluateGraphicsApi() {
    if (apiInfo.evaluated)
        return;
    apiInfo.evaluated = true;

    if (!loaded)
        loadNewerOpenGLFunctions();

    const char* versionStr = (const char*)glGetString(GL_VERSION);
    if (!versionStr) {
        apiInfo.reason = "Could not read the OpenGL version";
        return;
    }

    log::info("OpenGL version string: {}", versionStr);
    log::info("OpenGL renderer: {}", (const char*)glGetString(GL_RENDERER));

    int major = 0, minor = 0;
    const char* prefix = "OpenGL ES ";
    if (strncmp(versionStr, prefix, strlen(prefix)) != 0 || sscanf(versionStr + strlen(prefix), "%d.%d", &major, &minor) != 2) {
        apiInfo.reason = fmt::format("Unknown OpenGL version: {}", versionStr);
        return;
    }

    if (major < 3 || (major == 3 && minor < 1)) {
        apiInfo.reason = fmt::format(
            "Bismuth needs OpenGL ES 3.1 (compute shaders), but your GPU driver only gives the game OpenGL ES {}.{}",
            major, minor
        );
        return;
    }

    if (
        !glDispatchCompute || !glMemoryBarrier || !glDrawArraysIndirect ||
        !glBindBufferBase || !glBindBufferRange || !glUniform1ui ||
        !bismuth_glGenVertexArrays || !bismuth_glBindVertexArray || !bismuth_glDeleteVertexArrays
    ) {
        apiInfo.reason = "Your GPU driver is missing OpenGL ES 3.1 functions";
        return;
    }

    GLint maxBindings = 0, maxComputeBlocks = 0, maxVertexBlocks = 0, maxBlockSize = 0;
    glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &maxBindings);
    glGetIntegerv(GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS, &maxComputeBlocks);
    glGetIntegerv(GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS, &maxVertexBlocks);
    glGetIntegerv(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, &maxBlockSize);
    glGetError(); // swallow errors in case any of the queries were rejected

    log::info("GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS: {}", maxBindings);
    log::info("GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS: {}", maxComputeBlocks);
    log::info("GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS: {}", maxVertexBlocks);
    log::info("GL_MAX_SHADER_STORAGE_BLOCK_SIZE: {}", byteSizeToString(maxBlockSize));

    if (maxVertexBlocks < REQUIRED_VERTEX_STORAGE_BLOCKS) {
        apiInfo.reason = fmt::format(
            "Your GPU does not allow storage buffers in vertex shaders ({} supported, {} needed)",
            maxVertexBlocks, REQUIRED_VERTEX_STORAGE_BLOCKS
        );
        return;
    }

    if (maxComputeBlocks < REQUIRED_COMPUTE_STORAGE_BLOCKS) {
        apiInfo.reason = fmt::format(
            "Your GPU supports too few storage buffers in compute shaders ({} supported, {} needed)",
            maxComputeBlocks, REQUIRED_COMPUTE_STORAGE_BLOCKS
        );
        return;
    }

    if (maxBindings < REQUIRED_STORAGE_BUFFER_BINDINGS) {
        apiInfo.reason = fmt::format(
            "Your GPU supports too few storage buffer bindings ({} supported, {} needed)",
            maxBindings, REQUIRED_STORAGE_BUFFER_BINDINGS
        );
        return;
    }

    apiInfo.nativeMultiDraw = bismuth_glMultiDrawArraysIndirectEXT != nullptr && hasExtension("GL_EXT_multi_draw_indirect");
    log::info("GL_EXT_multi_draw_indirect: {}", apiInfo.nativeMultiDraw ? "yes" : "no (using one draw call per work group)");

    apiInfo.supported = true;
}

bool isGraphicsApiSupported(std::string* reason) {
    evaluateGraphicsApi();
    if (!apiInfo.supported && reason)
        *reason = apiInfo.reason;
    return apiInfo.supported;
}

bool hasNativeMultiDrawIndirect() {
    evaluateGraphicsApi();
    return apiInfo.nativeMultiDraw;
}

void multiDrawArraysIndirect(GLenum mode, uintptr_t byteOffset, uint32_t drawCount, uint32_t stride) {
    if (drawCount == 0)
        return;

    if (apiInfo.nativeMultiDraw) {
        bismuth_glMultiDrawArraysIndirectEXT(mode, (const void*)byteOffset, (GLsizei)drawCount, (GLsizei)stride);
        return;
    }

    for (uint32_t i = 0; i < drawCount; i++)
        glDrawArraysIndirect(mode, (const void*)(byteOffset + (uintptr_t)i * stride));
}

void barrierAfterCullingCompute() {
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_COMMAND_BARRIER_BIT);
}

static GLuint objectDrawVAO = 0;

uint32_t getObjectDrawVAO() {
    if (!objectDrawVAO)
        glGenVertexArrays(1, &objectDrawVAO);
    return objectDrawVAO;
}

void destroyObjectDrawVAO() {
    if (objectDrawVAO) {
        glDeleteVertexArrays(1, &objectDrawVAO);
        objectDrawVAO = 0;
    }
}

static EGLContext rememberedContext = EGL_NO_CONTEXT;

void rememberGLContext() {
    rememberedContext = eglGetCurrentContext();
}

bool hasGLContextChanged() {
    return rememberedContext != EGL_NO_CONTEXT && eglGetCurrentContext() != rememberedContext;
}

#else // !GEODE_ANDROID

/////////////////////////////////////////////
////////////////// WINDOWS //////////////////
/////////////////////////////////////////////

struct CastableFuncPtr {
    void* ptr;

    template <typename T>
    operator T() {
        return (T)ptr;
    }
};

inline void* glGetProcAddressRaw(const char* name) {
    return (void*)wglGetProcAddress(name);
}

inline CastableFuncPtr glGetProcAddress(const char* name) {
    return (CastableFuncPtr)glGetProcAddressRaw(name);
}

void loadNewerOpenGLFunctions() {
    glMultiDrawElementsIndirect = glGetProcAddress("glMultiDrawElementsIndirect");
    glMultiDrawArraysIndirect = glGetProcAddress("glMultiDrawArraysIndirect");
    glDispatchCompute = glGetProcAddress("glDispatchCompute");
    glSpecializeShader = glGetProcAddress("glSpecializeShader");
    glGetProgramResourceIndex = glGetProcAddress("glGetProgramResourceIndex");
    glShaderStorageBlockBinding = glGetProcAddress("glShaderStorageBlockBinding");

    loaded = true;
}

bool isGraphicsApiSupported(std::string* reason) {
    if (isOpenGLAtLeastVersion(4, 3))
        return true;

    if (reason)
        *reason = "Your GPU does not support the required OpenGL 4.3";
    return false;
}

bool hasNativeMultiDrawIndirect() {
    return true;
}

void multiDrawArraysIndirect(GLenum mode, uintptr_t byteOffset, uint32_t drawCount, uint32_t stride) {
    glMultiDrawArraysIndirect(mode, (const void*)byteOffset, drawCount, stride);
}

void barrierAfterCullingCompute() {
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_COMMAND_BARRIER_BIT);
}

uint32_t getObjectDrawVAO() {
    return 0; // desktop OpenGL (compatibility profile) draws fine without one
}

void destroyObjectDrawVAO() {}

void rememberGLContext() {}

bool hasGLContextChanged() {
    return false;
}

#endif
