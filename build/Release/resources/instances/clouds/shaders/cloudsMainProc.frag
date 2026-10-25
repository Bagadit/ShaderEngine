#version 460 core

uniform sampler2D cloudsNoiseMid;
uniform sampler2D whiteNoise;
uniform sampler2D cloudsPre;

layout (location = 1) uniform float width;
layout (location = 2) uniform float height;

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

layout (location = 8) uniform float time;

in vec2 fragPos;

out vec4 fragColor;

vec3 lightDir = normalize(vec3(0.8f, 1.0f, 1.2f));

float cloudsHeight = 0.f;

highp float rand(vec3 co)
{
    highp float a = 12.9898;
    highp float b = 78.233;
    highp float c = 43758.5453;
    highp float dt= dot(vec2(dot(co.xz ,vec2(a,b)), dot(co.yz ,vec2(a,b))) ,vec2(a,b));
    highp float sn= mod(dt,3.14);
    return fract(sin(sn) * c);
}

int noisePixels = 180;
float noise(vec2 p) {
	//return texture(whiteNoise, p * 0.5f * height / float(noisePixels)).r * 2.f - 0.5f;
	//return texture(whiteNoise, p).r * 2.f - 0.5f;
	return rand(vec3(p.x, p.y, 0.f));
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

	return pow(max((t - 0.4f) * 10.f, 0.f), 0.5f) * 8.0f;
}

int marchLighting = 6;
float cloudLighting(vec3 ps) {
	float interval = 0.075f;

	vec3 p = ps + lightDir * 0.25f;
	float scattering = 0.f;
	for (int i = 0; i < marchLighting; i++) {
		float d = density(p);
		scattering += d * interval * 0.25f;
		p += lightDir * interval;
	}

	return max(1.f - scattering, 0.f);
}

int marchSamples = 256;
vec4 cloudsMarch(vec3 pn, vec3 px) {
	float len = min(length(pn - px), 200.f * (1.f + max(abs(cameraPosition.y - cloudsHeight) - 1.f, 0.f)));
	if (len <= 0.0001f) {
		return vec4(0.f);
	}
	vec3 pxn = px - pn;
	pxn *= len / length(pxn);
	px = pxn + pn;

	float interval = 1.f / float(marchSamples);

	vec3 p1;
	vec3 p2 = px;

	vec4 accValues = vec4(1.f, 0.f, 0.f, 0.f);
	for (int i = marchSamples - 1; i >= 0; i--) {
		float t = float(i) * interval;
		p1 = p2;
		p2 = mix(pn, px, pow(t, 2));
		float n = noise(fragPos + t * 100.f);
		vec3 p = mix(p1, p2, n);
		float interLen = length(p1 - p2);
		float dens = density(p);
		
		float depth = length((p - cameraPosition) * vec3(1.f, 0.5f, 1.f));
		vec3 values = vec3(cloudLighting(p), 0.f, depth);
		accValues.rgb = mix(accValues.rgb, values.rgb, min(dens * interLen / (accValues.a + 0.1f), 1.f));
		accValues.a = mix(accValues.a, 1.f, min(dens * interLen, 1.f));
	}
	accValues.rg = min(accValues.rg, vec2(1.f));
	accValues.a = min(accValues.a, 1.f);
	return accValues;
}

void main() {
    vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	float cameraDst = clamp(abs(cameraPosition.y - cloudsHeight) - 1.f, 0.f, 10.f) * 0.1f;

	vec4x2 castSolution = rayCastBox(cameraPosition, rayDiraction, vec3(cameraPosition.x, cloudsHeight, cameraPosition.z), vec3(5000.f, mix(10.f, 1.f, cameraDst), 5000.f));
	vec3 cast1 = vec3(0.f);
	vec3 cast2 = vec3(0.f);
	if (castSolution.v1.w > 0.5f) {
		cast1 = castSolution.v1.xyz;
		cast2 = castSolution.v2.xyz;
	} else if (castSolution.v2.w > 0.5f) {
		cast1 = cameraPosition;
		cast2 = castSolution.v2.xyz;
	}

	vec4 cloudsValues = vec4(0.f);
	if (cast1 != cast2) {
		cloudsValues = cloudsMarch(cast1, cast2);
	}

    fragColor = cloudsValues;
}