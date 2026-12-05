#version 460 core

layout(location = 0) in vec2 aPos;

layout(location = 2) uniform float width;
layout(location = 3) uniform float height;

out vec2 position;

void main()
{
	float aspect = width / height;
	gl_Position = vec4(aPos, 0.0f , 1.0);

	position = aPos * vec2(aspect, 1.0f);
}