/*
    This header file is shared between the shaders and
    the actual c++ source code of the mod.

    The 'GLSL' macro variable is only present in the
    shader code and can be used to disinguish
*/

#ifdef __cplusplus
#pragma once

#include <common.hpp>
#include <renderer/SAOBuffer.hpp>

#define CREATE_ALIGNED_STRUCT(Name_, Base_, Align_) \
    struct alignas(Align_) Name_ : public Base_ { \
        Name_() = default; \
        Name_(const Base_& v) : Base_(v) {} \
    };

CREATE_ALIGNED_STRUCT(std430vec2, glm::vec2, 8)
CREATE_ALIGNED_STRUCT(std430vec3, glm::vec3, 16)
CREATE_ALIGNED_STRUCT(std430vec4, glm::vec4, 16)
CREATE_ALIGNED_STRUCT(std430mat2, glm::mat2, 8)
CREATE_ALIGNED_STRUCT(std430mat3, glm::mat3, 16)
CREATE_ALIGNED_STRUCT(std430mat4, glm::mat4, 16)

// Set the correct std430 alignments
#define vec2 std430vec2
#define vec3 std430vec3
#define vec4 std430vec4
#define mat2 std430mat2
#define mat3 std430mat3
#define mat4 std430mat4
#define bool unsigned int
#define uint unsigned int

struct alignas(4) RGBA {
    u8 r, g, b, a;

#ifdef __cplusplus
    auto operator<=>(const RGBA&) const = default;
#endif
};

// In GLSL, these defines are set by the renderer
#define GROUP_ID_LIMIT     0
#define TOTAL_OBJECT_COUNT 0

#define GLSL_ONLY(D)
#define CPP_ONLY(D) D

#define UNIFORM_BUFFER(_BINDING) struct
#define STORAGE_BUFFER(_BINDING) struct

#else // GLSL

#define SPRITE_SHEET_GAME_1   0
#define SPRITE_SHEET_GAME_2   1
#define SPRITE_SHEET_TEXT     2
#define SPRITE_SHEET_FIRE     3
#define SPRITE_SHEET_SPECIAL  4
#define SPRITE_SHEET_GLOW     5
#define SPRITE_SHEET_PIXEL    6
#define SPRITE_SHEET_UNK      7
#define SPRITE_SHEET_PARTICLE 8

#define RGBA uint
#define BitmapThing uint

const float PI = 3.1415926535897932384626433832795;

vec2 rotatePointAroundOrigin(vec2 point, float angleInRadians) {
    float rotSin = sin(angleInRadians);
    float rotCos = cos(angleInRadians);

    return vec2(
        point.x * rotCos - point.y * rotSin,
        point.x * rotSin + point.y * rotCos
    );
}

mat2 rotationMatrix(float angleInRadians) {
    float s = sin(angleInRadians);
    float c = cos(angleInRadians);

    return mat2(
         c, s,
        -s, c
    );
}

mat2 scaleMatrix(vec2 scale) {
    return mat2(
        scale.x, 0,
        0, scale.y
    );
}

#define BITMAP_GET(B, I) ( ( (B)[(I) >> 5] >> ((I) & 0x1f) ) & 1u )

#define GET_LOW16(V)  ( (V)       & 0xffffu )
#define GET_HIGH16(V) ( (V >> 16) & 0xffffu )

#define GLSL_ONLY(D) D
#define CPP_ONLY(D)

#define UNIFORM_BUFFER(BindingId_) layout (std140, binding = BindingId_) uniform
#define STORAGE_BUFFER(BindingId_) layout (std430, binding = BindingId_) buffer

#endif // GLSL

#include "hsv.h"

////////////////////////////////////////////////////
//// UNIFORM BUFFERS AND SHADER STORAGE BUFFERS ////
////////////////////////////////////////////////////

/*
    Buffer bindings.

    Some phone GPUs only allow 8 shader storage buffers in a compute shader,
    so the culling shader uses exactly 8 (the color channels are a uniform buffer):
      0 group states, 1 object infos, 2 input sprites, 3 work groups + draw commands,
      4 pre culled sprites (+ sprite remap), 5 raw sprites, 6 pulse entries, 7 culled indicies
    The vertex buffer (only used by the drawing shader) shares binding 0 and gets
    re-bound before every draw.
*/

// Uniform buffers
#define COLOR_CHANNEL_BUFFER_BINDING 0
#define GAME_STATE_BUFFER_BINDING    1

// Shader storage buffers
#define GROUP_STATE_BUFFER_BINDING       0
#define OBJECT_INFO_BUFFER_BINDING       1
#define INPUT_SPRITE_BUFFER_BINDING      2
#define WORK_GROUP_BUFFER_BINDING        3
#define DRAW_COMMAND_BUFFER_BINDING      3
#define PRE_CULLED_SPRITE_BUFFER_BINDING 4
#define RAW_SPRITE_BUFFER_BINDING        5
#define PULSE_ENTRY_BUFFER_BINDING       6
#define CULLED_TRI_INDEX_BUFFER          7
#define VERTEX_BUFFER_BINDING            0

/*
    One entry per sprite in drawing order, written by the cpu.
    This also replaces the old sprite remap buffer.
*/
struct PreCulledSprite {
    vec2 startPosition;
    uint groupCombinationIndex;
    // Index into the input sprite buffer
    uint spriteIndex;
};

/*
    One entry per sprite, written by the culling compute shader and read
    by the vertex shader.
*/
struct RawSprite {
    vec2 position;
    uint color;
    uint _padding;
    // mat2 stored as a vec4 (xy = first column, zw = second column)
    vec4 localTransform;
};

/*
    This is the structure of the draw command to be executed by
    glMultiDrawArraysIndirect. The first 4 members are the actual command,
    the rest is the work group info read by the culling compute shader
    (this saves one storage buffer).
*/
struct DrawCommand {
    uint count;
    uint instanceCount;
    uint first;
    uint baseInstance;

    uint inputSpriteStart;
    uint inputSpriteEnd;
    // This tells the compute shader where to output the indicies in the culled index buffer
    uint culledIndexBufferOutputIndex;
    uint _padding;
};

struct ObjectVertex {
    vec2 positionOffset;
    vec2 texCoord;
    uint spriteIndex;
};

STORAGE_BUFFER(CULLED_TRI_INDEX_BUFFER) CulledTriIndexBuffer {
    uint u_culledTriIndicies[CPP_ONLY(0)];
};

#ifndef DRAW_SHADER
STORAGE_BUFFER(PRE_CULLED_SPRITE_BUFFER_BINDING) PreCulledSpriteBuffer {
    PreCulledSprite u_preCulledSprites[CPP_ONLY(0)];
};
#endif

STORAGE_BUFFER(RAW_SPRITE_BUFFER_BINDING) RawSpriteBuffer {
    RawSprite u_rawSprites[CPP_ONLY(0)];
};

#include "gameStateBuffer.h"
#include "rawSpriteBuffer.h"
#include "workGroupBuffer.h"

// The drawing shader only needs the game state (and the buffers above), all the
// other buffers are for the culling shader. Leaving them out keeps the binding
// points of the drawing shader free (the vertex buffer shares binding 0).
#ifndef DRAW_SHADER
#include "colorChannelBuffer.h"
#include "groupStateBuffer.h"
#include "objectInfoBuffer.h"
#include "inputSpriteBuffer.h"
#include "pulseEntryBuffer.h"
#endif

#ifndef GLSL
// Remove the changed alignments
#undef vec2
#undef vec3
#undef vec4
#undef mat2
#undef mat3
#undef mat4
#undef bool
#undef uint
#undef HSV
#undef UNIFORM_BUFFER
#undef STORAGE_BUFFER
#endif