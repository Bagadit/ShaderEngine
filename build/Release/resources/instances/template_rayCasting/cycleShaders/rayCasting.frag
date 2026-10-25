#version 460 core

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

in vec2 fragPos;

out vec4 fragColor;

vec3 objectPos = vec3(0.f, 0.f, -5.f);
vec3 objectColor = vec3(0.25f, 0.5f, 0.25f);
float objectRadius = 0.5f;

vec3 lightDir = normalize(vec3(0.8f, 1.0f, 1.2f));
vec3 lightColor = vec3(1.0f, 0.98f, 0.9f);

struct vec4x2 {
	vec4 v1;
	vec4 v2;
};

vec4x2 rayCastSphere(vec3 rayPos, vec3 rayDir, vec3 spherePos, float sphereRadius) {
	vec3 W = rayPos - spherePos;
	float A = dot(rayDir, rayDir);
	float B = 2.f * dot(W, rayDir);
	float C = dot(W, W) - sphereRadius * sphereRadius;
	float D = B * B - 4.f * A * C;

	vec4 solution1 = vec4(0.f);
	vec4 solution2 = vec4(0.f);

	if (D >= 0.f) {
		float t1 = (-B - sqrt(D)) / (2.f * A);
		float t2 = (-B + sqrt(D)) / (2.f * A);

		solution1 = vec4(rayPos + rayDir * t1, 1.f);
		solution2 = vec4(rayPos + rayDir * t2, 1.f);

		if (dot(rayPos - solution1.xyz, rayDir) > 0.f) {
			solution1.w = 0.f;
		}
		if (dot(rayPos - solution2.xyz, rayDir) > 0.f) {
			solution2.w = 0.f;
		}
	}
	return vec4x2(solution1, solution2);
}
vec3 sphereNormal(vec3 p) {
	return normalize(p);
}

vec4x2 rayCastBox(vec3 rayPos, vec3 rayDir, vec3 pos, vec3 radius) {
	vec3 w = rayPos - pos;

	vec3 tp = (radius - w) / rayDir;
	vec3 tn = (-radius - w) / rayDir;

	vec3 tmin = min(tp, tn);
	vec3 tmax = max(tp, tn);

	float t1 = max(max(tmin.x, tmin.y), tmin.z);
	float t2 = min(min(tmax.x, tmax.y), tmax.z);

	vec4 solution1 = vec4(0.f);
	vec4 solution2 = vec4(0.f);

	if (t1 <= t2) {
		solution1 = vec4(rayPos + rayDir * t1, 1.f);
		solution2 = vec4(rayPos + rayDir * t2, 1.f);

		if (dot(rayPos - solution1.xyz, rayDir) > 0.f) {
			solution1.w = 0.f;
		}
		if (dot(rayPos - solution2.xyz, rayDir) > 0.f) {
			solution2.w = 0.f;
		}
	}
	return vec4x2(solution1, solution2);
}

void main() {
	vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	vec3 color = lightColor * pow(max(dot(rayDiraction, lightDir), 0.f), 1000.0);

	//vec4x2 sphereSolution = rayCastSphere(cameraPosition, rayDiraction, objectPos, 1.f);
	//vec3 olColor = objectColor * (max(dot(lightDir, sphereNormal(sphereSolution.v1.xyz - objectPos)), 0.f) + 0.2f);
	//color = mix(color, olColor, sphereSolution.v1.w);

	vec4x2 boxSolution = rayCastBox(cameraPosition, rayDiraction, objectPos, vec3(1.f, 0.2f, 2.f));
	vec3 olColor = objectColor * (max(dot(lightDir, sphereNormal(boxSolution.v1.xyz - objectPos)), 0.f) + 0.2f);
	color = mix(color, olColor, boxSolution.v1.w);
	
	fragColor = vec4(color, 1.0f);
}