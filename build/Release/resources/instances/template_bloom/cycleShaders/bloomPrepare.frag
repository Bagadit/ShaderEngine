#version 460 core

uniform sampler2D scene;

in vec2 texPos;

out vec3 fragColor;

vec3 toneMapping(vec3 color, float exposure) {
	return 1.f - exp(-color * exposure);
}

void main() {
    vec3 color = texture(scene, texPos).rgb;
    /*if (color.r < 0.8f) {
        color.r = 0.f;
    }
    if (color.g < 0.8f) {
        color.g = 0.f;
    }
    if (color.b < 0.8f) {
        color.b = 0.f;
    }*/
    color = toneMapping(color, 0.005f);
    
    fragColor = color;
}