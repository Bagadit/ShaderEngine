#version 460 core

uniform sampler2D scene;

layout(location = 1) uniform float scale;
layout(location = 2) uniform float scroll;

in vec2 texPos;

out vec3 fragColor;

vec3 toneMapping(vec3 color, float exposure) {
	return 1.f - exp(-color * exposure);
}
vec3 gammaCorrection(vec3 color, float gamma) {
	return pow(color, vec3(1.f / gamma));
}

void main() {
    vec3 color = texture(scene, texPos).rgb;
    color = toneMapping(color, scale);
    color = gammaCorrection(color, exp(scroll * 0.1f));

    fragColor = color;
}