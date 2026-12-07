#pragma once

#include <Geode/platform/platform.hpp>
#include <Geode/cocos/platform/CCGL.h>

#include <cstdint>
#include <string>

#ifdef GEODE_IS_ANDROID

/*
    ANDROID (OpenGL ES 3.1)

    Cocos2d on Android only hands us the OpenGL ES 2.0 headers, but Bismuth
    needs compute shaders, shader storage buffers and indirect draws, which
    are core in OpenGL ES 3.1. Everything newer than ES 2.0 is therefore
    loaded at runtime through eglGetProcAddress (see gl.cpp) and the constants
    that the ES 2.0 headers lack are defined here.

    Note: the GL context that Geometry Dash creates is requested as ES 2.0,
    but nearly every Android driver then hands out its newest ES version.
    gl.cpp checks GL_VERSION and the real limits before Bismuth turns on.
*/

#ifndef GL_BUFFER
#define GL_BUFFER 0x82E0
#endif
#ifndef GL_SHADER
#define GL_SHADER 0x82E1
#endif
#ifndef GL_PROGRAM
#define GL_PROGRAM 0x82E2
#endif
#ifndef GL_DYNAMIC_COPY
#define GL_DYNAMIC_COPY 0x88EA
#endif
#ifndef GL_UNIFORM_BUFFER
#define GL_UNIFORM_BUFFER 0x8A11
#endif
#ifndef GL_SHADER_STORAGE_BUFFER
#define GL_SHADER_STORAGE_BUFFER 0x90D2
#endif
#ifndef GL_DRAW_INDIRECT_BUFFER
#define GL_DRAW_INDIRECT_BUFFER 0x8F3F
#endif
#ifndef GL_COMPUTE_SHADER
#define GL_COMPUTE_SHADER 0x91B9
#endif
#ifndef GL_SHADER_STORAGE_BARRIER_BIT
#define GL_SHADER_STORAGE_BARRIER_BIT 0x00002000
#endif
#ifndef GL_ALL_BARRIER_BITS
#define GL_ALL_BARRIER_BITS 0xFFFFFFFF
#endif
#ifndef GL_COMMAND_BARRIER_BIT
#define GL_COMMAND_BARRIER_BIT 0x00000040
#endif
#ifndef GL_MAX_SHADER_STORAGE_BLOCK_SIZE
#define GL_MAX_SHADER_STORAGE_BLOCK_SIZE 0x90DE
#endif
#ifndef GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS
#define GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS 0x90DD
#endif
#ifndef GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS
#define GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS 0x90D6
#endif
#ifndef GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS
#define GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS 0x90DB
#endif
#ifndef GL_MAX_COMBINED_SHADER_STORAGE_BLOCKS
#define GL_MAX_COMBINED_SHADER_STORAGE_BLOCKS 0x90DC
#endif
#ifndef GL_VERTEX_ARRAY_BINDING
#define GL_VERTEX_ARRAY_BINDING 0x85B5
#endif
#ifndef GL_WRITE_ONLY
#define GL_WRITE_ONLY 0x88B9
#endif
#ifndef GL_READ_WRITE
#define GL_READ_WRITE 0x88BA
#endif
#ifndef GL_MAP_READ_BIT
#define GL_MAP_READ_BIT 0x0001
#endif

typedef void (*BismuthPFN_DispatchCompute)(GLuint, GLuint, GLuint);
typedef void (*BismuthPFN_MemoryBarrier)(GLbitfield);
typedef void (*BismuthPFN_DrawArraysIndirect)(GLenum, const void*);
typedef void (*BismuthPFN_MultiDrawArraysIndirect)(GLenum, const void*, GLsizei, GLsizei);
typedef void (*BismuthPFN_BindBufferBase)(GLenum, GLuint, GLuint);
typedef void (*BismuthPFN_BindBufferRange)(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr);
typedef void (*BismuthPFN_Uniform1ui)(GLint, GLuint);
typedef void* (*BismuthPFN_MapBufferRange)(GLenum, GLintptr, GLsizeiptr, GLbitfield);
typedef GLboolean (*BismuthPFN_UnmapBuffer)(GLenum);
typedef void (*BismuthPFN_GenVertexArrays)(GLsizei, GLuint*);
typedef void (*BismuthPFN_BindVertexArray)(GLuint);
typedef void (*BismuthPFN_DeleteVertexArrays)(GLsizei, const GLuint*);

#ifndef GLAD_API_CALL
#define GLAD_API_CALL extern
#endif

GLAD_API_CALL BismuthPFN_DispatchCompute bismuth_glDispatchCompute;
#define glDispatchCompute bismuth_glDispatchCompute
GLAD_API_CALL BismuthPFN_MemoryBarrier bismuth_glMemoryBarrier;
#define glMemoryBarrier bismuth_glMemoryBarrier
GLAD_API_CALL BismuthPFN_DrawArraysIndirect bismuth_glDrawArraysIndirect;
#define glDrawArraysIndirect bismuth_glDrawArraysIndirect
GLAD_API_CALL BismuthPFN_MultiDrawArraysIndirect bismuth_glMultiDrawArraysIndirectEXT;
GLAD_API_CALL BismuthPFN_BindBufferBase bismuth_glBindBufferBase;
#define glBindBufferBase bismuth_glBindBufferBase
GLAD_API_CALL BismuthPFN_BindBufferRange bismuth_glBindBufferRange;
#define glBindBufferRange bismuth_glBindBufferRange
GLAD_API_CALL BismuthPFN_Uniform1ui bismuth_glUniform1ui;
#define glUniform1ui bismuth_glUniform1ui
GLAD_API_CALL BismuthPFN_MapBufferRange bismuth_glMapBufferRange;
GLAD_API_CALL BismuthPFN_UnmapBuffer bismuth_glUnmapBufferCore;

/*
    Cocos2d redirects glGenVertexArrays & co. to the OES extension functions,
    which are only valid if the driver exposes GL_OES_vertex_array_object.
    Bismuth uses its own pointers (core functions on ES 3.0+).
*/
GLAD_API_CALL BismuthPFN_GenVertexArrays bismuth_glGenVertexArrays;
GLAD_API_CALL BismuthPFN_BindVertexArray bismuth_glBindVertexArray;
GLAD_API_CALL BismuthPFN_DeleteVertexArrays bismuth_glDeleteVertexArrays;

#undef glGenVertexArrays
#undef glBindVertexArray
#undef glDeleteVertexArrays
#define glGenVertexArrays bismuth_glGenVertexArrays
#define glBindVertexArray bismuth_glBindVertexArray
#define glDeleteVertexArrays bismuth_glDeleteVertexArrays

#else // !GEODE_ANDROID

/*
    This file adds the required OpenGL 4.3 functions as
    the GLEW in Cocos2d only supports up to OpenGL 4.2
*/

#define GL_BUFFER 0x82E0
#define GL_SHADER 0x82E1
#define GL_PROGRAM 0x82E2
#define GL_SHADER_BINARY_FORMAT_SPIR_V 0x9551
#define GL_COMPUTE_SHADER 0x91B9
#define GL_SHADER_STORAGE_BLOCK 0x92E6
#define GL_SHADER_STORAGE_BUFFER 0x90D2
#define GL_MAX_SHADER_STORAGE_BLOCK_SIZE 0x90DE
#define GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS 0x90DD

#ifndef GLAD_API_CALL
#define GLAD_API_CALL extern
#endif

typedef void (*PFNGLMULTIDRAWELEMENTSINDIRECTPROC)(GLenum mode, GLenum type, const void * indirect, GLsizei drawcount, GLsizei stride);
typedef void (*PFNGLMULTIDRAWARRAYSINDIRECTPROC)(GLenum mode, const void * indirect, GLsizei drawcount, GLsizei stride);
typedef void (*PFNGLDISPATCHCOMPUTEPROC)(GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z);
typedef void (*PFNGLSPECIALIZESHADERPROC)(GLuint shader, const GLchar *pEntryPoint, GLuint numSpecializationConstants, const GLuint *pConstantIndex, const GLuint *pConstantValue);
typedef GLuint (*PFNGLGETPROGRAMRESOURCEINDEXPROC)(GLuint program, GLenum programInterface, const GLchar * name);
typedef void (*PFNGLSHADERSTORAGEBLOCKBINDINGPROC)(GLuint program, GLuint storageBlockIndex, GLuint storageBlockBinding);

GLAD_API_CALL PFNGLMULTIDRAWELEMENTSINDIRECTPROC glad_glMultiDrawElementsIndirect;
#define glMultiDrawElementsIndirect glad_glMultiDrawElementsIndirect
GLAD_API_CALL PFNGLMULTIDRAWARRAYSINDIRECTPROC glad_glMultiDrawArraysIndirect;
#define glMultiDrawArraysIndirect glad_glMultiDrawArraysIndirect
GLAD_API_CALL PFNGLDISPATCHCOMPUTEPROC glad_glDispatchCompute;
#define glDispatchCompute glad_glDispatchCompute
GLAD_API_CALL PFNGLSPECIALIZESHADERPROC glad_glSpecializeShader;
#define glSpecializeShader glad_glSpecializeShader
GLAD_API_CALL PFNGLGETPROGRAMRESOURCEINDEXPROC glad_glGetProgramResourceIndex;
#define glGetProgramResourceIndex glad_glGetProgramResourceIndex
GLAD_API_CALL PFNGLSHADERSTORAGEBLOCKBINDINGPROC glad_glShaderStorageBlockBinding;
#define glShaderStorageBlockBinding glad_glShaderStorageBlockBinding

#endif // GEODE_ANDROID

bool hasLoadedNewerOpenGLFunctions();
void loadNewerOpenGLFunctions();

void storeVAO();
void restoreVAO();

/*
    Does the current OpenGL context have everything Bismuth needs?

    - Windows: OpenGL 4.3
    - Android: OpenGL ES 3.1 (or newer) with enough shader storage blocks
               for the culling compute shader and the drawing vertex shader

    If not, `reason` (when given) is filled with a short explanation that can be
    shown to the player. Requires a current GL context.
*/
bool isGraphicsApiSupported(std::string* reason = nullptr);

/*
    Draws `drawCount` indirect draw commands (tightly packed DrawCommand structs,
    starting at `byteOffset` inside the buffer bound to GL_DRAW_INDIRECT_BUFFER).

    On Windows this is glMultiDrawArraysIndirect. On Android it uses
    GL_EXT_multi_draw_indirect when the driver has it and otherwise falls back
    to one glDrawArraysIndirect call per command.
*/
void multiDrawArraysIndirect(GLenum mode, uintptr_t byteOffset, uint32_t drawCount, uint32_t stride);

/*
    Makes sure the output of the culling compute shader is visible to the
    vertex shader (shader storage buffers) and to the indirect draw (command
    buffer). OpenGL ES drivers for tiled mobile GPUs really need this.
*/
void barrierAfterCullingCompute();

/*
    Android only: true if glMultiDrawArraysIndirect is available natively.
    Without it every work group costs one draw call, so Bismuth uses fewer.
*/
bool hasNativeMultiDrawIndirect();

/*
    Vertex array object that Bismuth binds while drawing objects.

    OpenGL ES 3.1 requires a non-zero VAO for indirect draws.
*/
uint32_t getObjectDrawVAO();
void destroyObjectDrawVAO();

/*
    Android destroys the whole GL context when the app is paused on some devices,
    which invalidates every buffer, program and VAO Bismuth created. These let
    the renderer notice that and stop touching dead GL objects.
    (Both are no-ops on Windows.)
*/
void rememberGLContext();
bool hasGLContextChanged();
