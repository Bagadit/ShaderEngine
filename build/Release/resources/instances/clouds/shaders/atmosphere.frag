#version 460 core

uniform sampler2D clouds;

layout (location = 1) uniform float width;
layout (location = 2) uniform float height;

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

layout (location = 8) uniform float time;

in vec2 fragPos;

out vec3 fragColor;

vec3 lightDir = normalize(vec3(0.8f, 1.0f, 1.2f));
vec3 lightColor = vec3(1.0f, 0.98f, 0.9f);

vec3 skyColor = vec3(0.5f, 0.8f, 1.f);
vec3 ambientLightColor = vec3(0.1f, 0.2f, 0.4f);

void main() {
    vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	float solFactor = pow(max(dot(rayDiraction, lightDir), 0.f), 1000.0) * 2.f;
	vec3 color = mix(skyColor, lightColor, min(solFactor, 1.f));

	vec4 cloudsValues = texture(clouds, (fragPos * 0.5f * vec2(height / width, 1.f) + 0.5f));
	vec3 cloudsColor = mix(ambientLightColor * 0.5f, lightColor, cloudsValues.r);

    fragColor = mix(mix(color, cloudsColor, cloudsValues.a), skyColor, 1.f - exp(-cloudsValues.z * 0.01f));
	//fragColor = mix(color, cloudsColor, cloudsValues.a);
}