#version 460 core

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

in vec2 fragPos;

out vec4 fragColor;

float criticalMinDist = 0.0001f;
float criticalMaxDist = 10000.0f;

vec3 objectPos = vec3(0.5, 0.5, 0.5);
vec3 objectColor = vec3(0.25, 0.5, 0.25);
float objectRadius = 0.5;

vec3 lightDir = normalize(vec3(0.8, 1.0, 1.2));
vec3 lightColor = vec3(1.0, 0.98, 0.9);

float sdBall(vec3 p, float r) {
	return length(p) - r;
}

float sdEllipsoid(vec3 p, vec3 r) {
	float k0 = length(p / r);
	float k1 = length(p / (r * r));
	return k0 * (k0 - 1.f) / k1;
}

float sdBox(vec3 p, vec3 b) {
	vec3 q = abs(p) - b;
	return min(max(q.x, max(q.y, q.z)), 0.f) + length(max(q, 0.f));
}

float sdRoundBox(vec3 p, vec3 b, float r) {
	vec3 q = abs(p) - b + r;
	return min(max(q.x, max(q.y, q.z)), 0.f) + length(max(q, 0.f)) - r;
}

float sdTorus(vec3 p, vec2 t)
{
  vec2 q = vec2(length(p.xz) - t.x, p.y);
  return length(q) - t.y;
}

float sdScene(vec3 p) {
	float ballSurfDist = sdBall(p - vec3(0.f, 0.f, -5.f), 1.f);
	float boxSurfDist = sdBox(p - vec3(5.f, 0.f, -5.f), vec3(1.f, 1.5f, 0.2f));
	float rboxSurfDist = sdRoundBox(p - vec3(10.f, 0.f, -5.f), vec3(1.f, 1.5f, 0.2f), 0.1f);
	float torusSurfDist = sdTorus(p - vec3(15.f, 0.f, -5.f), vec2(1.f, 0.2f));

	return min(min(ballSurfDist, torusSurfDist), min(boxSurfDist, rboxSurfDist));
}

float dif = 0.00001f;
vec3 sdSceneGradient(vec3 p) {
	vec3 d = vec3(
		sdScene(p + vec3(dif, 0.f, 0.f)),
		sdScene(p + vec3(0.f, dif, 0.f)),
		sdScene(p + vec3(0.f, 0.f, dif))
	) - sdScene(p);
	return d / dif;
}

vec3 rayMarch() {
	vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	vec3 rayPos = cameraPosition;

	float surfDist;
	float shading = 0.f;
	for (float i = 0.0; i < 1.0; i += 0.0001)
	{
		//surfDist = (length(fract(rayPos) - objectPos) - objectRadius + pow(abs(floor(rayPos.x)), 2) * 0.01 + pow(abs(floor(rayPos.y)), 2) * 0.01 + pow(abs(floor(rayPos.z)), 2) * 0.01); //ball of balls
		//surfDist = -(length(fract(rayPos) - objectPos) - objectRadius - pow(abs(floor(rayPos.x)), 2) * 0.001 - pow(abs(floor(rayPos.y)), 2) * 0.001 - pow(abs(floor(rayPos.z)), 2) * 0.001); //spunch

		surfDist = sdScene(rayPos);
		//surfDist = min(ballSurfDist, surfDist);

		//surfDist -= 0.1f;

		shading += 0.01f * (1.f - shading);

		if (surfDist < criticalMinDist || surfDist > criticalMaxDist) {
			break;
		}

		rayPos += surfDist * rayDiraction;
	}

	shading = 0.f;

	if (surfDist >= criticalMinDist) {
		return mix(lightColor * pow(max(dot(rayDiraction, lightDir), 0.f), 1000.0), lightColor, shading);
	}
	else {
		float dotAngle = dot(normalize(sdSceneGradient(rayPos)), lightDir);
		return mix(objectColor * (max(dotAngle, 0.f) + 0.2f), lightColor, shading);
	}
}

void main() {
	vec3 color = rayMarch();
	
	fragColor = vec4(color, 1.0f);
}