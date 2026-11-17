#version 460 core

uniform sampler2D tex;

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

layout (location = 8) uniform float time;

in vec2 fragPos;

out vec3 fragColor;

/*
	random generator
    by Spatial
    05 July 2013
	https://stackoverflow.com/questions/4200224/random-noise-functions-for-glsl
*/

uint hash( uint x ) {
    x += ( x << 10u );
    x ^= ( x >>  6u );
    x += ( x <<  3u );
    x ^= ( x >> 11u );
    x += ( x << 15u );
    return x;
}

uint hash( uvec2 v ) { return hash( v.x ^ hash(v.y)                         ); }
uint hash( uvec3 v ) { return hash( v.x ^ hash(v.y) ^ hash(v.z)             ); }
uint hash( uvec4 v ) { return hash( v.x ^ hash(v.y) ^ hash(v.z) ^ hash(v.w) ); }

float floatConstruct( uint m ) {
    const uint ieeeMantissa = 0x007FFFFFu;
    const uint ieeeOne      = 0x3F800000u;

    m &= ieeeMantissa;
    m |= ieeeOne;

    float  f = uintBitsToFloat( m );
    return f - 1.0;
}

float rand( float x ) { return floatConstruct(hash(floatBitsToUint(x))); }
float rand( vec2  v ) { return floatConstruct(hash(floatBitsToUint(v))); }
float rand( vec3  v ) { return floatConstruct(hash(floatBitsToUint(v))); }
float rand( vec4  v ) { return floatConstruct(hash(floatBitsToUint(v))); }

float PI = acos(-1);

vec3 objectPos = vec3(0.f, 0.f, -5.f);
vec3 objectColor = vec3(0.5f, 1.f, 0.5f);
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

vec2 polarCoord(vec3 p) {
	float dxz = length(p.xz);
	float adder = (p.x < 0.f) ? 0.5f : 0.f;
	return vec2((atan(p.z / p.x) * 0.5f / PI + 0.25f + adder), atan(p.y / dxz) / PI + 0.5f);
}

void main() {
	vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f)
		+ cameraRight * fragPos.x + cameraUp * fragPos.y);

	vec3 color = lightColor * pow(max(dot(rayDiraction, lightDir), 0.f), 1000.0);

	vec4x2 sphereSolution = rayCastSphere(cameraPosition, rayDiraction, objectPos, 1.f);
	objectColor = texture(tex, polarCoord(sphereSolution.v1.xyz - objectPos)).rgb;
	vec3 olColor = objectColor * (max(dot(lightDir, sphereNormal(sphereSolution.v1.xyz - objectPos)),
		0.f) * 0.8f + 0.2f);
	color = mix(color, olColor, sphereSolution.v1.w);
	
	color *= (sin(time) * 0.1f + 1.f);
	fragColor = color + (rand(fragPos) - 0.5f) / 255.f;
}