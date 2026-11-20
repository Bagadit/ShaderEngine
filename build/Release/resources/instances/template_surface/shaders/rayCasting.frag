#version 460 core

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

uniform sampler2D tex;
uniform sampler2D map;

in vec2 fragPos;

out vec4 fragColor;

vec3 lightDir = normalize(vec3(0.8f, 1.0f, 1.2f));
vec3 lightColor = vec3(1.0f, 0.98f, 0.9f);

vec3 skyColor = vec3(0.5f, 0.7f, 0.9f);

float planePos = 0.f;

struct vec4x2 {
	vec4 v1;
	vec4 v2;
};

vec4 rayCastPlaneXZ(vec3 p0, vec3 d, float py) {
	vec3 w = p0 - vec3(0.f, py, 0.f);
	float t = - w.y / d.y;
	vec4 solution = vec4(0.f);
	if (t > 0.f) {
		solution = vec4(p0 + d * t, 1.f);
	}
	return solution;
}

float heightFunc(vec2 p) {
	return -texture(map, p * 0.005f).r * 40.f;
}

void main() {
	vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	vec3 color = lightColor * pow(max(dot(rayDiraction, lightDir), 0.f), 1000.0) + skyColor;

	vec4 planeSolution = rayCastPlaneXZ(cameraPosition, rayDiraction, -1.f);
	vec3 intersection;
	if (cameraPosition.y > planePos) {
		intersection = planeSolution.xyz;
	} else {
		intersection = cameraPosition;
		planeSolution.w = 1.f;
	}

	for (int i = 0; i < 100; i++) {
		float height = heightFunc(intersection.xz) + planePos;
		if (abs(intersection.y - height) <= 0.01f) {
			break;
		}
		if (intersection.y > planePos + 0.0001f) {
			planeSolution.w = 0.f;
			break;
		}
		intersection += rayDiraction * (intersection.y - height) * 0.75f;
	}

	vec3 objectColor = texture(tex, intersection.xz * 0.1f).rgb;

	float diff = 0.001f;
	float h00 = heightFunc(intersection.xz);
	float hX0 = heightFunc(intersection.xz + vec2(diff, 0.f));
	float h0Y = heightFunc(intersection.xz + vec2(0.f, diff));
	vec2 gradient = vec2( hX0 - h00, h0Y - h00) / diff;
	vec3 normal = normalize(vec3(-gradient.x, 1.f, -gradient.y));

	vec3 olColor = objectColor * max(dot(lightDir, normal) * 0.8f + 0.2f, 0.2f);
	olColor = mix(olColor, skyColor, 1.f - exp(-length(cameraPosition - intersection.xyz) * 0.005f));
	color = mix(color, olColor, planeSolution.w);
	
	fragColor = vec4(color, 1.0f);
}