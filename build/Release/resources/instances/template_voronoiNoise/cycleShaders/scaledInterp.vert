#version 460 core

layout (location = 0) in vec2 aPos;

layout (location = 1) uniform float width;
layout (location = 2) uniform float height;

out vec2 fragPos;

void main() {
    float aspect = width / height;
	fragPos = aPos * vec2(aspect, 1.0f);

    gl_Position = vec4(aPos, 0.f, 1.f);
}