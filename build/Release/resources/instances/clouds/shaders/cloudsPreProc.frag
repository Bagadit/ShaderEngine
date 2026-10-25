#version 460 core

uniform sampler2D cloudsNoiseMid;
uniform sampler2D whiteNoise;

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

float cloudsHeight = 0.f;

int noisePixels = 1024;
float noise(vec2 p) {
	return texture(whiteNoise, p * vec2(width, height) / float(noisePixels)).r;
}

struct vec4x2 {
	vec4 v1;
	vec4 v2;
};

vec4x2 rayCastBox(vec3 p, vec3 v, vec3 c, vec3 r) {
	vec3 w = p - c;

	vec3 tp = (r - w) / v;
	vec3 tn = (-r - w) / v;

	vec3 tmin = min(tp, tn);
	vec3 tmax = max(tp, tn);

	float t1 = max(max(tmin.x, tmin.y), tmin.z);
	float t2 = min(min(tmax.x, tmax.y), tmax.z);

	vec4 s1 = vec4(0.f);
	vec4 s2 = vec4(0.f);

	if (t1 <= t2) {
		s1 = vec4(p + v * t1, 1.f);
		s2 = vec4(p + v * t2, 1.f);

		if (dot(p - s1.xyz, v) > 0.f) {
			s1.w = 0.f;
		}
		if (dot(p - s2.xyz, v) > 0.f) {
			s2.w = 0.f;
		}
	}
	return vec4x2(s1, s2);
}

float density(vec3 p) {
	float d = texture(cloudsNoiseMid, p.xz * 0.0005f).r;
	float h = p.y - cloudsHeight - 0.1f;
	//float m = (-pow(abs((h * 0.6f + 0.42f) * (exp(-(h * 0.6f + 0.42f) * 10.f) + 1.f)),2) + 1.f) * (-pow(h, 4) * 2.f + pow(h, 2) * 1.5f + 0.7f);
	float m = -pow(abs((h * 0.6f + 0.42f) * (exp(-(h * 0.6f + 0.42f) * 10.f) + 1.f)),2) + 1.f;
	float t = pow((d - 0.35f)* 1.75f, 0.5) * (m + max(h, 0.f) * 0.5f);

	return pow(max((t - 0.4f) * 10.f, 0.f), 0.25f) * 4.0f;
}

int marchSamples = 1024;
vec3 cloudsMarch(vec3 pn, vec3 px) {
	float len = min(length(pn - px), 100.f * (1.f + length(pn - cameraPosition) * 0.1f));
	//float len = 100.f;
	float interLen = len / float(marchSamples);
	float interval = interLen / length(pn - px);

	vec3 accValues = vec3(-1.f, -1.f, 0.f);
	for (int i = 0; i < marchSamples; i++) {
		float t = float(i) * interval;

		vec3 p = mix(pn, px,  t + interval * noise(fragPos));
		float d = density(p);
		float depth = length((p - cameraPosition));

		if (d > 0.f && accValues.x < 0.1f) {
			accValues.x = max(depth - interval * 2.f, 0.f);
		}
		accValues.y = depth + interval * 2.f;
		accValues.z = mix(accValues.z, 1.f, min(d * interLen, 1.f));
		if (accValues.z >= 0.9f) {
			break;
		}
	}
	if (accValues.x < 0.1f) {
		accValues.y = -1.f;
	}
	accValues.z = min(accValues.z, 1.f);
	return accValues;
}

void main() {
    vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	vec4x2 castSolution = rayCastBox(cameraPosition, rayDiraction, vec3(cameraPosition.x, cloudsHeight, cameraPosition.z), vec3(5000.f, 1.2f, 5000.f));
	vec3 cast1 = vec3(0.f);
	vec3 cast2 = vec3(0.f);
	if (castSolution.v1.w > 0.5f) {
		cast1 = castSolution.v1.xyz;
		cast2 = castSolution.v2.xyz;
	} else if (castSolution.v2.w > 0.5f) {
		cast1 = cameraPosition;
		cast2 = castSolution.v2.xyz;
	}

	vec3 values = vec3(-1.f, -1.f, 0.f);
	float k = 0.f;
	if (cast1 != cast2) {
		values = cloudsMarch(cast1, cast2);
	}

    fragColor = values;
}