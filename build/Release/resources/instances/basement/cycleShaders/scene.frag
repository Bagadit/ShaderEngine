#version 460 core

uniform sampler2D wallsColorMap;
uniform sampler2D floorColorMap;
uniform sampler2D floorNormalMap;

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

in vec2 fragPos;

out vec4 fragColor;

float criticalMinDist = 0.0001f;
float criticalMaxDist = 1000.0f;

vec3 lightColor = vec3(1.0, 0.8, 0.6);

float smin(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

float smax(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(a, b, h) + k * h * (1.0 - h);
}

float sdXCapsule( vec3 p, float l, float r )
{
  p.x -= clamp(p.x, 0.f, l);
  return length( p ) - r;
}
float sdYCapsule( vec3 p, float l, float r )
{
  p.y -= clamp(p.y, 0.f, l);
  return length( p ) - r;
}
float sdZCapsule( vec3 p, float l, float r )
{
  p.z -= clamp(p.z, 0.f, l);
  return length( p ) - r;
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

float railingRadius = 0.005f;
float sdScene(vec3 p) {
	vec3 fp = vec3(
		(fract(p.x * 0.4f + 0.5f) - 0.5f) / 0.4f,
		(fract(p.y * 1.f + 0.5f) - 0.5f) / 1.f,
		(fract(p.z * 0.4f + 0.5f) - 0.5f) / 0.4f
	);

	float wallsDist = -sdRoundBox(fp, vec3(1.f, 4.f, 1.f), 0.01f);

	float platformDist = -sdRoundBox(fp * vec3(1.f, 0.f, 1.f), vec3(0.795f), 0.01f);
	platformDist = smax(platformDist, abs(fp.y) - 0.01f, 0.01f);

	float xTunnelDist = -sdRoundBox(fp - vec3(0.f, 0.2f, 0.f), vec3(4.f, 0.2f, 0.5f), 0.01f);
	float yTunnelDist = -sdRoundBox(fp - vec3(0.f, 0.2f, 0.f), vec3(0.5f, 0.2f, 4.f), 0.01f);

	wallsDist = smax(wallsDist, max(xTunnelDist, yTunnelDist), 0.005f);

	float railingsDist = sdXCapsule(fp + vec3(0.8f, -0.12f, 0.8f), 1.6f, railingRadius);
	railingsDist = min(railingsDist, sdXCapsule(fp + vec3(0.8f, -0.12f, -0.8f), 1.6f, railingRadius));
	railingsDist = min(railingsDist, sdZCapsule(fp + vec3(0.8f, -0.12f, 0.8f), 1.6f, railingRadius));
	railingsDist = min(railingsDist, sdZCapsule(fp + vec3(-0.8f, -0.12f, 0.8f), 1.6f, railingRadius));

	vec3 fpx = vec3(
		(abs(fp.x) < 0.85f) ? fract(fp.x * 10.f + 0.5f) * 0.1f - 0.05f : 10.f,
		fp.y,
		fract(fp.z / 1.6f) * 1.6f - 0.8f
	);
	railingsDist = min(railingsDist, sdYCapsule(fpx, 0.12f, railingRadius));

	vec3 fpz = vec3(
		fract(fp.x / 1.6f) * 1.6f - 0.8f,
		fp.y,
		(abs(fp.z) < 0.85f) ? fract(fp.z * 10.f + 0.5f) * 0.1f - 0.05f : 10.f
	);
	railingsDist = min(railingsDist, sdYCapsule(fpz, 0.12f, railingRadius));

	return smin(wallsDist,min(platformDist, railingsDist), 0.005f);
}

float dif = 0.0001f;
vec3 sdSceneGradient(vec3 p) {
	vec3 d = vec3(
		sdScene(p + vec3(dif, 0.f, 0.f)),
		sdScene(p + vec3(0.f, dif, 0.f)),
		sdScene(p + vec3(0.f, 0.f, dif))
	) - sdScene(p);
	return d / dif;
}

float calcLightFog(vec3 p, vec3 l) {
	vec3 q = (p - l) * 0.75f;
	return 1.f / pow(length(q), 3);
}
float calcLightShadows(vec3 p, vec3 n, vec3 tn, vec3 l, vec3 r, float s) {
	vec3 q = p - l;
	float factor = 1.f;
	vec3 rayPos = p + tn * 0.01f;
	for (float i = 0; i < 1.f; i += 0.01f) {
		float dist = min(sdScene(rayPos), length(rayPos - l));
		if (length(l - rayPos) < 0.01f) {
			factor = 1.f;
			break;
		}
		if (dist < 0.001f) {
			factor = 0.f;
			break;
		}
		rayPos += normalize(l - rayPos) * dist;
	}
	float diffuse = factor / (q.x * q.x + q.y * q.y + q.z * q.z) * max(-dot(normalize(q), n), 0.f);
	float specular = factor * pow(max(dot(normalize(r), -normalize(q)), 0.f), pow(s, 2) * 300.f + 1.f) * pow(s, 2) * 8.f;
	return diffuse + specular;
}

vec3 lightPos000 = vec3(0.f, 0.7f, -0.95f);
vec3 lightPosX00 = vec3(2.5f, 0.7f, -0.95f);
vec3 lightPos00Z = vec3(0.f, 0.7f, 1.55f);
vec3 lightPosX0Z = vec3(2.5f, 0.7f, 1.55f);

vec3 lightPos0Y0 = vec3(0.f, 1.7f, -0.95f);
vec3 lightPosXY0 = vec3(2.5f, 1.7f, -0.95f);
vec3 lightPos0YZ = vec3(0.f, 1.7f, 1.55f);
vec3 lightPosXYZ = vec3(2.5f, 1.7f, 1.55f);

float sceneLightingFog(vec3 p) {
	vec3 fp = vec3(
		(fract(p.x * 0.4f)) / 0.4f,
		(fract(p.y * 1.f - 0.7f) + 0.7f) / 1.f,
		(fract(p.z * 0.4f + 0.4f) - 0.4f) / 0.4f
	);

	float light = 0;
	light += calcLightFog(fp, lightPos000);
	light += calcLightFog(fp, lightPosX00);
	light += calcLightFog(fp, lightPos00Z);
	light += calcLightFog(fp, lightPosX0Z);

	light += calcLightFog(fp, lightPos0Y0);
	light += calcLightFog(fp, lightPosXY0);
	light += calcLightFog(fp, lightPos0YZ);
	light += calcLightFog(fp, lightPosXYZ);

	return min(light, 100.f);
}
float sceneLightingShadows(vec3 p, vec3 n, vec3 tn, vec3 r, float s) {
	vec3 fp = vec3(
		(fract(p.x * 0.4f)) / 0.4f,
		(fract(p.y * 1.f - 0.7f) + 0.7f) / 1.f,
		(fract(p.z * 0.4f + 0.4f) - 0.4f) / 0.4f
	);

	float light = 0;
	light += calcLightShadows(fp, n, tn, lightPos000, r, s);
	light += calcLightShadows(fp, n, tn, lightPosX00, r, s);
	light += calcLightShadows(fp, n, tn, lightPos00Z, r, s);
	light += calcLightShadows(fp, n, tn, lightPosX0Z, r, s);

	light += calcLightShadows(fp, n, tn, lightPos0Y0, r, s);
	light += calcLightShadows(fp, n, tn, lightPosXY0, r, s);
	light += calcLightShadows(fp, n, tn, lightPos0YZ, r, s);
	light += calcLightShadows(fp, n, tn, lightPosXYZ, r, s);

	return min(light, 100.f);
}

vec3 rayMarch() {
	vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	vec3 rayPos = cameraPosition;
	vec3 rayPosLast = rayPos;

	float surfDist = sdScene(rayPos);
	float scattering = 0.f;
	vec3 scatterColor = lightColor * 0.1f;
	for (float i = 0.f; i < 1.f; i += 0.001f) {
		rayPos += surfDist * rayDiraction;

		vec3 samplePos = (rayPos + rayPosLast) * 0.5f;
		scatterColor += sceneLightingFog(samplePos) * length(rayPos - rayPosLast) *
			(1.f - scattering) / (1.f + length(scatterColor)) * 0.1f * lightColor;
		scattering += (1.f - exp(-max(surfDist, 0.f) * 0.05f)) * (1.f - scattering);

		surfDist = sdScene(rayPos);

		if (surfDist < criticalMinDist || surfDist > criticalMaxDist) {
			break;
		}

		rayPosLast = rayPos;
	}
	//scattering = 1.f - exp(-length(rayPos - cameraPosition) * 0.1f);

	float floorFactor = clamp(2.f - abs(fract(rayPos.y + 0.5f) - 0.5f) * 100.f, 0.f, 1.f);
	float railingsFactor = clamp(1.f - (max(abs((fract(rayPos.x * 0.4f + 0.5f) - 0.5f) / 0.4),
		abs((fract(rayPos.z * 0.4f + 0.5f) - 0.5f) / 0.4f)) - 0.81f) * 20.f, 0.f, 1.f);

	vec3 trueNormal = normalize(sdSceneGradient(rayPos));

	vec4 wallsTexXY = texture(wallsColorMap, rayPos.xy * 0.5f);
	vec4 wallsTexXZ = texture(wallsColorMap, rayPos.xz * 0.5f);
	vec4 wallsTexYZ = texture(wallsColorMap, vec2(rayPos.z, rayPos.y) * 0.5f);
	vec4 wallsTexPlaced = wallsTexXY * pow(abs(trueNormal.z), 2) + wallsTexXZ * pow(abs(trueNormal.y), 2) + wallsTexYZ * pow(abs(trueNormal.x), 2);

	vec4 floorTexPlaced = texture(floorColorMap, rayPos.xz * 2.f);

	vec4 railingsTexXY = texture(floorColorMap, rayPos.xy * 2.f);
	vec4 railingsTexXZ = texture(floorColorMap, rayPos.xz * 2.f);
	vec4 railingsTexYZ = texture(floorColorMap, vec2(rayPos.z, rayPos.y) * 2.f);
	vec4 railingsTexPlaced = railingsTexXY * pow(abs(trueNormal.z), 2) + railingsTexXZ * pow(abs(trueNormal.y), 2) + railingsTexYZ * pow(abs(trueNormal.x), 2);

	vec4 texPlaced = mix(wallsTexPlaced, floorTexPlaced, floorFactor);
	texPlaced = mix(texPlaced, railingsTexPlaced, railingsFactor);

	//vec2 chn = vec2(sin(rayPos.x * 400.f) * 0.1f, sin(rayPos.z * 400.f) * 0.1f);
	vec2 chn = mix(vec2(0.5f), texture(floorNormalMap, rayPos.xz * 2.f).rg, floorFactor) - 0.5f;
	//chn = vec2(0.f);
	vec3 nXY = vec3(chn.x, chn.y, 1.f);
	vec3 nXZ = vec3(chn.x, 1.f, chn.y);
	vec3 nYZ = vec3(1.f, chn.y, chn.x);
	vec3 nXYn = vec3(chn.x, chn.y, -1.f);
	vec3 nXZn = vec3(chn.x, -1.f, chn.y);
	vec3 nYZn = vec3(-1.f, chn.y, chn.x);
	vec3 nPlaced = nXY * pow(max(trueNormal.z, 0.f), 1) + nXZ * pow(max(trueNormal.y, 0.f), 1) + nYZ * pow(max(trueNormal.x, 0.f), 1) +
		nXYn * pow(max(-trueNormal.z, 0.f), 1) + nXZn * pow(max(-trueNormal.y, 0.f), 1) + nYZn * pow(max(-trueNormal.x, 0.f), 1);
	vec3 normal = normalize(nPlaced);

	vec3 reflected = reflect(rayDiraction, normal);
	float lighting = sceneLightingShadows(rayPos, normal, trueNormal, reflected, texPlaced.a);
	vec3 surfColor = texPlaced.rgb * (lighting + 0.1f) * lightColor;

	return mix(surfColor, scatterColor, scattering);
}

void main() {
	vec3 color = rayMarch();
	
	fragColor = vec4(color, 1.0f);
}