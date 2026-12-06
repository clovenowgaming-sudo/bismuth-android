#pragma once

/*
    Tiny GLSL preprocessor used instead of glslang.

    It only does what Bismuth actually needs from it:
      - resolves `#include "file"` (recursively, each file at most once)
      - evaluates #ifdef / #ifndef / #else / #endif so the C++ half of the
        shared headers (which has `#include <common.hpp>` etc.) is skipped
      - drops the `#extension GL_ARB_shading_language_include` line
      - prepends the version header and the macro definitions

    Everything else (#define, #undef, function-like macros...) is left for the
    driver's own GLSL preprocessor.

    It has no dependency on Geode so it can be unit tested on a host machine.
*/

#include <functional>
#include <map>
#include <optional>
#include <cctype>
#include <set>
#include <string>
#include <vector>

namespace shaderpp {

using ReadFileFn = std::function<std::optional<std::string>(const std::string& name)>;

enum class Stage { Vertex, Fragment, Compute };

inline std::string trimLeft(const std::string& s) {
    size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t'))
        i++;
    return s.substr(i);
}

/*
    Extracts the file name out of a line like:  #include "shared.h"
    Returns std::nullopt if the line is not an include directive.
*/
inline std::optional<std::string> parseInclude(const std::string& line) {
    std::string t = trimLeft(line);
    if (t.empty() || t[0] != '#')
        return std::nullopt;

    t = trimLeft(t.substr(1));
    if (t.compare(0, 7, "include") != 0)
        return std::nullopt;

    t = trimLeft(t.substr(7));
    if (t.size() < 2 || (t[0] != '"' && t[0] != '<'))
        return std::nullopt;

    char close = t[0] == '"' ? '"' : '>';
    size_t end = t.find(close, 1);
    if (end == std::string::npos)
        return std::nullopt;

    return t.substr(1, end - 1);
}

inline bool isIncludeExtensionLine(const std::string& line) {
    std::string t = trimLeft(line);
    return t.compare(0, 10, "#extension") == 0 &&
           t.find("GL_ARB_shading_language_include") != std::string::npos;
}


/*
    Splits a directive line such as "#ifdef FOO // comment" into
    ("ifdef", "FOO"). Returns false if the line is not a directive.
*/
inline bool parseDirective(const std::string& line, std::string& name, std::string& arg) {
    std::string t = trimLeft(line);
    if (t.empty() || t[0] != '#')
        return false;

    t = trimLeft(t.substr(1));

    size_t i = 0;
    while (i < t.size() && (isalnum((unsigned char)t[i]) || t[i] == '_'))
        i++;

    name = t.substr(0, i);
    t = trimLeft(t.substr(i));

    size_t j = 0;
    while (j < t.size() && (isalnum((unsigned char)t[j]) || t[j] == '_'))
        j++;

    arg = t.substr(0, j);
    return true;
}

struct CondState {
    bool parentActive;
    bool active;
    bool anyBranchTaken;
};

/*
    Recursively expands every #include. On failure returns std::nullopt and
    fills `error`.
*/
inline std::optional<std::string> expandIncludes(
    const std::string& source,
    const ReadFileFn& readFile,
    std::set<std::string>& alreadyIncluded,
    std::set<std::string>& defined,
    std::string& error,
    int depth = 0
) {
    if (depth > 16) {
        error = "#include nested too deeply";
        return std::nullopt;
    }

    std::string out;
    out.reserve(source.size());

    std::vector<CondState> conds;
    auto isActive = [&]() { return conds.empty() || conds.back().active; };

    size_t pos = 0;
    while (pos <= source.size()) {
        size_t end = source.find('\n', pos);
        bool lastLine = end == std::string::npos;
        std::string line = source.substr(pos, lastLine ? std::string::npos : end - pos);

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        std::string dir, arg;
        bool isDirective = parseDirective(line, dir, arg);

        if (isDirective && (dir == "ifdef" || dir == "ifndef")) {
            bool parent = isActive();
            bool cond = defined.count(arg) != 0;
            if (dir == "ifndef") cond = !cond;
            bool active = parent && cond;
            conds.push_back({parent, active, active});
        } else if (isDirective && dir == "else") {
            if (conds.empty()) { error = "#else without #if"; return std::nullopt; }
            auto& c = conds.back();
            c.active = c.parentActive && !c.anyBranchTaken;
            c.anyBranchTaken = c.anyBranchTaken || c.active;
        } else if (isDirective && dir == "endif") {
            if (conds.empty()) { error = "#endif without #if"; return std::nullopt; }
            conds.pop_back();
        } else if (isDirective && (dir == "if" || dir == "elif")) {
            error = "#if / #elif are not supported by the Bismuth shader preprocessor, use #ifdef / #ifndef";
            return std::nullopt;
        } else if (!isActive()) {
            // inside an inactive branch, drop the line
        } else if (isIncludeExtensionLine(line)) {
            // dropped
        } else if (auto name = parseInclude(line)) {
            if (alreadyIncluded.insert(*name).second) {
                auto content = readFile(*name);
                if (!content) {
                    error = "could not include header file: " + *name;
                    return std::nullopt;
                }

                auto expanded = expandIncludes(*content, readFile, alreadyIncluded, defined, error, depth + 1);
                if (!expanded)
                    return std::nullopt;

                out += *expanded;
                out += '\n';
            }
        } else {
            if (isDirective && dir == "define") defined.insert(arg);
            if (isDirective && dir == "undef")  defined.erase(arg);

            out += line;
            out += '\n';
        }

        if (lastLine)
            break;
        pos = end + 1;
    }

    if (!conds.empty()) {
        error = "unterminated #ifdef / #ifndef";
        return std::nullopt;
    }

    return out;
}

/*
    Everything that has to be at the very top of the shader.

    Android (and any other OpenGL ES target) gets GLSL ES 3.10, which is the
    version that adds compute shaders and shader storage buffers to ES.
*/
inline std::string makeHeader(bool gles) {
    if (gles) {
        return
            "#version 310 es\n"
            "precision highp float;\n"
            "precision highp int;\n"
            "precision highp sampler2D;\n";
    }

    return "#version 430\n";
}

inline std::optional<std::string> buildShaderSource(
    const std::string& mainSource,
    const std::map<std::string, std::string>& macroVariables,
    bool gles,
    const ReadFileFn& readFile,
    std::string& error
) {
    std::string pre = makeHeader(gles);
    pre += "#define GLSL\n";
    for (const auto& [k, v] : macroVariables)
        pre += "#define " + k + " " + v + "\n";

    std::set<std::string> included;
    std::set<std::string> defined = { "GLSL" };
    for (const auto& kv : macroVariables)
        defined.insert(kv.first);

    auto body = expandIncludes(mainSource, readFile, included, defined, error);
    if (!body)
        return std::nullopt;

    return pre + *body;
}

} // namespace shaderpp
