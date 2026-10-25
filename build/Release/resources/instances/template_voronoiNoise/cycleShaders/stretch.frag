#version 460 core

uniform sampler2D noise;

in vec2 fragPos;

out vec4 fragColor;

void main() {
    fragColor = vec4(vec3(texture(noise, fragPos).r), 1.f);
}