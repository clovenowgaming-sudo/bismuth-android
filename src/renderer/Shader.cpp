#include "Shader.hpp"
#include "ShaderPreprocessor.hpp"
#include "common.hpp"

#include <Geode/Geode.hpp>
#include <vector>
#include <optional>
#include <memory>

using namespace geode;

/*
    Shader loading.

    The original (Windows) version of Bismuth ran every shader through glslang
    just to get the `#include` preprocessor. glslang is gone: includes are now
    resolved by shaderpp (ShaderPreprocessor.hpp) and the final GLSL text is
    handed to the driver, which is also how OpenGL ES 3.1 wants it (there is no
    SPIR-V on OpenGL ES).

    Android -> "#version 310 es", Windows -> "#version 430"
*/

#ifdef GEODE_IS_ANDROID
static constexpr bool USE_GLES = true;
#else
static constexpr bool USE_GLES = false;
#endif

Shader::~Shader() {
    if (program)
        glDeleteProgram(program);
}

static void printErrorLog(const std::string& str) {
    size_t pos = 0;
    while (pos < str.size()) {
        size_t end = str.find('\n', pos);
        if (end == std::string::npos)
            end = str.size();

        std::string line = str.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty() && line[0] != '\0')
            log::error("    {}", line);

        pos = end + 1;
    }
}

static std::optional<std::string> buildShaderSourceFromFile(
    const asp::fs::Path& path,
    const std::map<std::string, std::string>& macroVariables
) {
    auto source = readResourceFile(path);
    if (!source) {
        geode::log::error("could not find shader at path: {}", path);
        return std::nullopt;
    }

    auto readInclude = [](const std::string& name) -> std::optional<std::string> {
        return readResourceFile(name);
    };

    std::string error;
    auto result = shaderpp::buildShaderSource(source.value(), macroVariables, USE_GLES, readInclude, error);
    if (!result) {
        geode::log::error("failed to preprocess shader {}: {}", path, error);
        return std::nullopt;
    }

    return result;
}

static bool isShaderSuccessOrPrintError(u32 shader, i32 type, const std::string& name) {
    i32 success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        i32 logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);

        std::string log(std::max(logLength, 1), '\0');
        glGetShaderInfoLog(shader, (GLsizei)log.size(), NULL, log.data());

        const char* shaderType = "<unknown>";
        switch (type) {
        case GL_VERTEX_SHADER: shaderType = "vertex"; break;
        case GL_FRAGMENT_SHADER: shaderType = "fragment"; break;
        case GL_COMPUTE_SHADER: shaderType = "compute"; break;
        }
        geode::log::error("failed to compile {} shader {}:", shaderType, name);
        printErrorLog(log);
        return false;
    }
    return true;
}

static u32 createShader(i32 type, const char* source, const std::string& name) {
    u32 shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    if (!isShaderSuccessOrPrintError(shader, type, name)) {
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

static u32 createShaderProgram(const std::vector<u32>& shaders) {
    u32 program = glCreateProgram();
    for (auto shader : shaders)
        glAttachShader(program, shader);
    glLinkProgram(program);

    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        i32 logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);

        std::string log(std::max(logLength, 1), '\0');
        glGetProgramInfoLog(program, (GLsizei)log.size(), NULL, log.data());

        geode::log::error("Failed to link shader program:");
        printErrorLog(log);
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

UPtr<Shader> Shader::create(
    const asp::fs::Path& vertexPath,
    const asp::fs::Path& fragmentPath,
    std::map<std::string, std::string> macroVariables
) {
    auto vertexSource   = buildShaderSourceFromFile(vertexPath, macroVariables);
    auto fragmentSource = buildShaderSourceFromFile(fragmentPath, macroVariables);

    if (!vertexSource || !fragmentSource)
        return nullptr;

    u32 vertexShader   = createShader(GL_VERTEX_SHADER, vertexSource.value().c_str(), vertexPath.string());
    u32 fragmentShader = createShader(GL_FRAGMENT_SHADER, fragmentSource.value().c_str(), fragmentPath.string());

    if (!vertexShader || !fragmentShader) {
        if (vertexShader)   glDeleteShader(vertexShader);
        if (fragmentShader) glDeleteShader(fragmentShader);
        return nullptr;
    }

    u32 program = createShaderProgram({vertexShader, fragmentShader});

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (program == 0)
        return nullptr;

    auto ret = std::make_unique<Shader>();
    ret->program = program;
    return ret;
}

UPtr<Shader> Shader::createCompute(const asp::fs::Path& path, std::map<std::string, std::string> macroVariables) {
    auto source = buildShaderSourceFromFile(path, macroVariables);
    if (!source)
        return nullptr;

    u32 shader = createShader(GL_COMPUTE_SHADER, source.value().c_str(), path.string());
    if (!shader)
        return nullptr;

    u32 program = createShaderProgram({shader});

    glDeleteShader(shader);

    if (program == 0)
        return nullptr;

    auto ret = std::make_unique<Shader>();
    ret->program = program;
    return ret;
}

void Shader::setMatrix4(u32 location, const float* data) {
    use();
    glUniformMatrix4fv(location, 1, GL_FALSE, data);
}

void Shader::setInt(u32 location, i32 value) {
    use();
    glUniform1i(location, value);
}

void Shader::setUInt(u32 location, u32 value) {
    use();
    glUniform1ui(location, value);
}

void Shader::setFloat(u32 location, float value) {
    use();
    glUniform1f(location, value);
}

void Shader::setVec2(u32 location, glm::vec2 value) {
    use();
    glUniform2f(location, value.x, value.y);
}

void Shader::setVec3(u32 location, glm::vec3 value) {
    use();
    glUniform3f(location, value.x, value.y, value.z);
}

void Shader::setVec4(u32 location, glm::vec4 value) {
    use();
    glUniform4f(location, value.x, value.y, value.z, value.w);
}

void Shader::setTexture(u32 location, i32 id, u32 texture) {
    use();
    glActiveTexture(GL_TEXTURE0 + id);
    glBindTexture(GL_TEXTURE_2D, texture);
    setInt(location, id);
}

void Shader::setTextureArray(u32 location, i32 count, u32* textures) {
    use();
    glUniform1iv(location, count, (i32*)textures);

    for (i32 i = 0; i < count; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
    }
}

void Shader::setTextureArray(u32 location, i32 count, cocos2d::CCTexture2D** textures) {
    use();
    std::vector<i32> integers;
    integers.resize(count);

    for (i32 i = 0; i < count; i++)
        integers[i] = i;

    glUniform1iv(location, count, integers.data());

    for (i32 i = 0; i < count; i++) {
        if (textures[i] == nullptr)
            continue;

        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]->getName());
    }
}
