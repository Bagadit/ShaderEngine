#version 460 core

uniform sampler2D wallsColorMap;
uniform sampler2D wallsNormalMap;
uniform sampler2D floorColorMap;
uniform sampler2D floorNormalMap;
uniform sampler2D railingsColorMap;
uniform sampler2D railingsNormalMap;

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

float sdYTorus(vec3 p, vec2 t)
{
  vec2 q = vec2(length(p.xz) - t.x, p.y);
  return length(q) - t.y;
}

float sdXTorus(vec3 p, vec2 t)
{
  vec2 q = vec2(length(p.yz) - t.x, p.x);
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

	platformDist = smax(platformDist, -sdRoundBox(fp - vec3(0.85f, 0.f, -0.75f), vec3(0.05f), 0.01f), 0.01f);
	platformDist = smax(platformDist, -sdRoundBox(fp - vec3(-0.85f, 0.f, 0.75f), vec3(0.05f), 0.01f), 0.01f);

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

	vec3 fpy = vec3(
		fp.x,
		(fract(fp.y / 0.06f + 0.5f) - 0.5f) * 0.06f,
		fp.z
	);
	railingsDist = min(railingsDist, sdYCapsule(fp - vec3(0.8f, -1.f, -0.7f), 2.f, railingRadius));
	railingsDist = min(railingsDist, sdYCapsule(fp - vec3(0.8f, -1.f, -0.8f), 2.f, railingRadius));
	railingsDist = min(railingsDist, sdZCapsule(fpy - vec3(0.8f, 0.0f, -0.8f), 0.1f, railingRadius));

	railingsDist = min(railingsDist, sdYCapsule(fp - vec3(-0.8f, -1.f, 0.7f), 2.f, railingRadius));
	railingsDist = min(railingsDist, sdYCapsule(fp - vec3(-0.8f, -1.f, 0.8f), 2.f, railingRadius));
	railingsDist = min(railingsDist, sdZCapsule(fpy - vec3(-0.8f, 0.0f, 0.7f), 0.1f, railingRadius));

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
	float lastDist = 0.f;
	for (float i = 0; i < 1.f; i += 0.01f) {
		float dist = min(sdScene(rayPos), length(rayPos - l));

		if (dist > lastDist) {
			factor = min(factor, (dist - 0.001f) * 200.f);
		}
		lastDist = dist;

		if (length(l - rayPos) < 0.1f) {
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
		abs((fract(rayPos.z * 0.4f + 0.5f) - 0.5f) / 0.4f)) - 0.81f) * 40.f, 0.f, 1.f);

	vec3 trueNormal = normalize(sdSceneGradient(rayPos));

	vec4 wallsTexXY = texture(wallsColorMap, rayPos.xy * 0.5f);
	vec4 wallsTexXZ = texture(wallsColorMap, rayPos.xz * 0.5f);
	vec4 wallsTexYZ = texture(wallsColorMap, vec2(rayPos.z, rayPos.y) * 0.5f);
	vec4 wallsTexPlaced = wallsTexXY * pow(abs(trueNormal.z), 2) + wallsTexXZ * pow(abs(trueNormal.y), 2) + wallsTexYZ * pow(abs(trueNormal.x), 2);

	vec4 floorTexPlaced = texture(floorColorMap, rayPos.xz * 2.f);

	vec4 railingsTexXY = texture(railingsColorMap, rayPos.xy * 2.f);
	vec4 railingsTexXZ = texture(railingsColorMap, rayPos.xz * 2.f);
	vec4 railingsTexYZ = texture(railingsColorMap, vec2(rayPos.z, rayPos.y) * 2.f);
	vec4 railingsTexPlaced = railingsTexXY * pow(abs(trueNormal.z), 2) + railingsTexXZ * pow(abs(trueNormal.y), 2) + railingsTexYZ * pow(abs(trueNormal.x), 2);

	vec4 texPlaced = mix(wallsTexPlaced, floorTexPlaced, floorFactor);
	texPlaced = mix(texPlaced, railingsTexPlaced, railingsFactor);



	vec2 wallsChnXY = texture(wallsNormalMap, rayPos.xy * 0.5f).rg - 0.5f;
	vec2 wallsChnXZ = texture(wallsNormalMap, rayPos.xz * 0.5f).rg - 0.5f;
	vec2 wallsChnYZ = texture(wallsNormalMap, vec2(rayPos.z, rayPos.y) * 0.5f).rg - 0.5f;
	vec3 wallsNormalPlaced = normalize(
		vec3(wallsChnXY.xy, 1.f) * max(trueNormal.z, 0.f) +
		vec3(wallsChnXZ.x, 1.f, wallsChnXZ.y) * max(trueNormal.y, 0.f) +
		vec3(1.f, wallsChnYZ.xy) * max(trueNormal.x, 0.f) +
		vec3(wallsChnXY.xy, -1.f) * max(-trueNormal.z, 0.f) +
		vec3(wallsChnXZ.x, -1.f, wallsChnXZ.y) * max(-trueNormal.y, 0.f) +
		vec3(-1.f, wallsChnYZ.xy) * max(-trueNormal.x, 0.f)
	);

	vec2 floorChnXY = texture(floorNormalMap, rayPos.xy * 2.f).rg - 0.5f;
	vec2 floorChnXZ = texture(floorNormalMap, rayPos.xz * 2.f).rg - 0.5f;
	vec2 floorChnYZ = texture(floorNormalMap, vec2(rayPos.z, rayPos.y) * 2.f).rg - 0.5f;
	vec3 floorNormalPlaced = normalize(
		vec3(floorChnXY.xy, 1.f) * max(trueNormal.z, 0.f) +
		vec3(floorChnXZ.x, 1.f, floorChnXZ.y) * max(trueNormal.y, 0.f) +
		vec3(1.f, floorChnYZ.xy) * max(trueNormal.x, 0.f) +
		vec3(floorChnXY.xy, -1.f) * max(-trueNormal.z, 0.f) +
		vec3(floorChnXZ.x, -1.f, floorChnXZ.y) * max(-trueNormal.y, 0.f) +
		vec3(-1.f, floorChnYZ.xy) * max(-trueNormal.x, 0.f)
	);

	vec2 railingsChnXY = texture(railingsNormalMap, rayPos.xy * 4.f).rg - 0.5f;
	vec2 railingsChnXZ = texture(railingsNormalMap, rayPos.xz * 4.f).rg - 0.5f;
	vec2 railingsChnYZ = texture(railingsNormalMap, vec2(rayPos.z, rayPos.y) * 4.f).rg - 0.5f;
	vec3 railingsNormalPlaced = normalize(
		vec3(railingsChnXY.xy, 1.f) * max(trueNormal.z, 0.f) +
		vec3(railingsChnXZ.x, 1.f, railingsChnXZ.y) * max(trueNormal.y, 0.f) +
		vec3(1.f, railingsChnYZ.xy) * max(trueNormal.x, 0.f) +
		vec3(railingsChnXY.xy, -1.f) * max(-trueNormal.z, 0.f) +
		vec3(railingsChnXZ.x, -1.f, railingsChnXZ.y) * max(-trueNormal.y, 0.f) +
		vec3(-1.f, railingsChnYZ.xy) * max(-trueNormal.x, 0.f)
	);

	vec3 normal = mix(wallsNormalPlaced, floorNormalPlaced, floorFactor);
	normal = mix(normal, railingsNormalPlaced, railingsFactor);

	vec3 reflected = reflect(rayDiraction, normal);
	float lighting = sceneLightingShadows(rayPos, normal, trueNormal, reflected, texPlaced.a);
	vec3 surfColor = texPlaced.rgb * (lighting + 0.2f) * lightColor;

	return mix(surfColor, scatterColor, scattering);
}

void main() {
	vec3 color = rayMarch();
	
	fragColor = vec4(color, 1.0f);
}