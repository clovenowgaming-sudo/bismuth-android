#define COLOR_CHANNEL_COUNT 1101

#define COLOR_CHANNEL_BG      1000u
#define COLOR_CHANNEL_G1      1001u
#define COLOR_CHANNEL_LINE    1002u
#define COLOR_CHANNEL_3DL     1003u
#define COLOR_CHANNEL_OBJ     1004u
#define COLOR_CHANNEL_P1      1005u
#define COLOR_CHANNEL_P2      1006u
#define COLOR_CHANNEL_LBG     1007u
#define COLOR_CHANNEL_G2      1009u
#define COLOR_CHANNEL_BLACK   1010u
#define COLOR_CHANNEL_WHITE   1011u
#define COLOR_CHANNEL_LIGHTER 1012u
#define COLOR_CHANNEL_MG      1013u
#define COLOR_CHANNEL_MG2     1014u

// Padded to a multiple of 4 so it can be a uvec4 array inside a uniform
// buffer (the color channels are a uniform buffer to save a storage buffer).
#define COLOR_CHANNEL_BUFFER_SIZE 1104

UNIFORM_BUFFER(COLOR_CHANNEL_BUFFER_BINDING) ColorChannelBuffer {
    CPP_ONLY(RGBA u_channelColors[COLOR_CHANNEL_BUFFER_SIZE];)
    GLSL_ONLY(uvec4 u_channelColors[COLOR_CHANNEL_BUFFER_SIZE / 4];)
};

#ifdef GLSL

vec4 getColorChannelColor(uint colorChannel) {
    return unpackUnorm4x8(u_channelColors[colorChannel >> 2u][colorChannel & 3u]);
}

#endif // GLSL