#version 460 core

uniform sampler2D imageM;

in vec2 texCoord;

out vec4 fragColor;

void main() {
    fragColor = vec4(vec3(1.f) - texture(imageM, texCoord).rgb, 1.f);
}