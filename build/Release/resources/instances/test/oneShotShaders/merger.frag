#version 460 core

uniform sampler2D image1;
uniform sampler2D image2;

in vec2 texCoord;

out vec4 fragColor;

void main() {
    fragColor = vec4(mix(texture(image1, texCoord).rgb, texture(image2, texCoord).rgb, 0.5f), 1.f);
}