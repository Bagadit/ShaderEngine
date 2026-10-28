#version 460 core

uniform sampler2D image;

layout (location = 1) uniform float width;
layout (location = 2) uniform float height;

in vec2 fragPos;

out vec3 fragColor;

float figure(vec2 p) {
	float v = sin(p.x * 100.f) - p.y * 15.f * exp(abs(p.x) * 20.f);
	float l = -(length(p) - 0.1f);
	return (v > -l * 10.f && v < l * 10.f) ? 1.f : 0.f;
}

vec3 white = vec3(1.f);
vec3 spectral = vec3(1.f, 0.f, 1.f);
vec3 complex = vec3(0.5f, 1.f, 0.2f);

vec2 figPos00 = vec2(-1.2f, 0.65f);
vec3 figColor00 = white * 0.1f;

vec2 figPos10 = vec2(-0.6f, 0.65f);
vec3 figColor10 = white * 0.5f;

vec2 figPos20 = vec2(0.f, 0.65f);
vec3 figColor20 = white * 1.f;

vec2 figPos30 = vec2(0.6f, 0.65f);
vec3 figColor30 = white * 2.f;

vec2 figPos40 = vec2(1.2f, 0.65f);
vec3 figColor40 = white * 10.f;


vec2 figPos01 = vec2(-1.2f, 0.f);
vec3 figColor01 = complex * 0.1f;

vec2 figPos11 = vec2(-0.6f, 0.f);
vec3 figColor11 = complex * 0.5f;

vec2 figPos21 = vec2(0.f, 0.f);
vec3 figColor21 = complex * 1.f;

vec2 figPos31 = vec2(0.6f, 0.f);
vec3 figColor31 = complex * 2.f;

vec2 figPos41 = vec2(1.2f, 0.f);
vec3 figColor41 = complex * 10.f;


vec2 figPos02 = vec2(-1.2f, -0.65f);
vec3 figColor02 = spectral * 0.1f;

vec2 figPos12 = vec2(-0.6f, -0.65f);
vec3 figColor12 = spectral * 0.5f;

vec2 figPos22 = vec2(0.f, -0.65f);
vec3 figColor22 = spectral * 1.f;

vec2 figPos32 = vec2(0.6f, -0.65f);
vec3 figColor32 = spectral * 2.f;

vec2 figPos42 = vec2(1.2f, -0.65f);
vec3 figColor42 = spectral * 10.f;

float k = 0.75f;

void main() {
	vec3 color = vec3(0.2f);

	if (fragPos.y > -0.95f) {
		color = mix(color, figColor00, figure((fragPos - figPos00) * k));
		color = mix(color, figColor10, figure((fragPos - figPos10) * k));
		color = mix(color, figColor20, figure((fragPos - figPos20) * k));
		color = mix(color, figColor30, figure((fragPos - figPos30) * k));
		color = mix(color, figColor40, figure((fragPos - figPos40) * k));

		color = mix(color, figColor01, figure((fragPos - figPos01) * k));
		color = mix(color, figColor11, figure((fragPos - figPos11) * k));
		color = mix(color, figColor21, figure((fragPos - figPos21) * k));
		color = mix(color, figColor31, figure((fragPos - figPos31) * k));
		color = mix(color, figColor41, figure((fragPos - figPos41) * k));

		color = mix(color, figColor02, figure((fragPos - figPos02) * k));
		color = mix(color, figColor12, figure((fragPos - figPos12) * k));
		color = mix(color, figColor22, figure((fragPos - figPos22) * k));
		color = mix(color, figColor32, figure((fragPos - figPos32) * k));
		color = mix(color, figColor42, figure((fragPos - figPos42) * k));
	} else {
		color = vec3(max(fragPos.x + width / height, 0.f));
		color *= vec3(2.f, 0.f, 0.f);
	}

	/*vec3 color = texture(image, fragPos / vec2(width / height * 2.f, 2.f) + 0.5f).rgb;
	color.r += pow(color.r * 1.5f, 2) * 1.5f;
	color.g += pow(color.g * 1.5f, 2) * 1.5f;
	color.b += pow(color.b * 1.5f, 2) * 1.5f;*/

	fragColor = color;
}