#version 460 core

uniform sampler2D whiteNoise;

in vec2 fragPos;

out vec3 fragColor;

void main() {
    fragColor = vec3(texture(whiteNoise, fragPos).r);
}