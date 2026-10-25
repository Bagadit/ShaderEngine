#version 460 core

uniform sampler2D cloudsRaw;

in vec2 texPos;

out vec4 fragColor;

void main() {
    fragColor = texture(cloudsRaw, texPos);
}