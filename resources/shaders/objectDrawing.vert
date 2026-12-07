#extension GL_ARB_shading_language_include:require

#define DRAW_SHADER
#include "shared.h"

//// VARIABLES TO BE TRANSFERED TO THE FRAGMENT SHADER ////
out vec2 t_texCoord;
out vec4 t_color;

//// VERTEX BUFFER ////
STORAGE_BUFFER(VERTEX_BUFFER_BINDING) VertexBuffer {
    ObjectVertex u_verticies[];
};

//// MAIN FUNCTION ////
void main() {
    uint vid = uint(gl_VertexID);
    uint vertexIndex = u_culledTriIndicies[vid / 3u] * 3u + vid % 3u;

    vec2 positionOffset = u_verticies[vertexIndex].positionOffset;
    vec2 texCoord       = u_verticies[vertexIndex].texCoord;
    uint spriteIndex    = u_verticies[vertexIndex].spriteIndex;

    RawSprite sprite = u_rawSprites[spriteIndex];
    mat2 localTransform = mat2(sprite.localTransform.xy, sprite.localTransform.zw);

    vec2 vertexPos = sprite.position + localTransform * positionOffset;

    gl_Position = u_mvp * vec4(vertexPos, 0.0, 1.0);

    t_color    = unpackUnorm4x8(sprite.color);
    t_texCoord = texCoord;
}