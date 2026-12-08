in vec2 t_texCoord;

uniform sampler2D u_historyFrame;
uniform float u_strength;

out vec4 FragColor;

// Drawn over the finished frame with alpha blending (SRC_ALPHA, ONE_MINUS_SRC_ALPHA):
// result = current * (1 - strength) + history * strength
void main() {
    FragColor = vec4(texture(u_historyFrame, t_texCoord).rgb, u_strength);
}
