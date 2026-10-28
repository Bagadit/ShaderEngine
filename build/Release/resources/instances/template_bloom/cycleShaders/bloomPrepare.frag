#version 460 core

uniform sampler2D scene;

in vec2 texPos;

out vec3 fragColor;

vec3 cutOutDarck(vec3 color, float deg) {
    color.r = pow(color.r, deg);
    color.g = pow(color.g, deg);
    color.b = pow(color.b, deg);
    return color;
}

vec3 toneMapping(vec3 color, float exposure) {
	return 1.f - exp(-color * exposure);
}

void main() {
    vec3 color = texture(scene, texPos).rgb;
    color = toneMapping(color, 0.5f) + color * 0.01f;
    color = cutOutDarck(color, 3);
    
    fragColor = color;
}