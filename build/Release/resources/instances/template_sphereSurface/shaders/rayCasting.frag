#version 460 core

layout (location = 3) uniform float cameraFov;

layout (location = 4) uniform vec3 cameraPosition;

layout (location = 5) uniform vec3 cameraRight;
layout (location = 6) uniform vec3 cameraUp;
layout (location = 7) uniform vec3 cameraForward;

layout (location = 8) uniform float time;

uniform sampler2D tex;
uniform sampler2D map;

in vec2 fragPos;

out vec3 fragColor;

float PI = acos(-1);

//vec3 lightDir = normalize(vec3(0.8f, 1.f, 1.2f));
vec3 lightDir = normalize(vec3(cos(time * 0.1f), cos(time * 0.1f), sin(time * 0.1f)));
vec3 lightColor = vec3(1.0f, 0.98f, 0.9f);

vec3 spherePos = vec3(0.f, 0.f, -3.f);
float sphereRadius = 1.f;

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

struct vec4x2 {
	vec4 v1;
	vec4 v2;
};
vec4x2 rayCastSphere(vec3 p0, vec3 d, vec3 o, float r) {
	vec3 W = p0 - o;
	float A = dot(d, d);
	float B = 2.f * dot(W, d);
	float C = dot(W, W) - r * r;
	float D = B * B - 4.f * A * C;

	vec4 solution1 = vec4(0.f);
	vec4 solution2 = vec4(0.f);

	if (D >= 0.f) {
		float t1 = (-B - sqrt(D)) / (2.f * A);
		float t2 = (-B + sqrt(D)) / (2.f * A);

		solution1 = vec4(p0 + d * t1, 1.f);
		solution2 = vec4(p0 + d * t2, 1.f);

		if (dot(p0 - solution1.xyz, d) > 0.f) {
			solution1.w = 0.f;
		}
		if (dot(p0 - solution2.xyz, d) > 0.f) {
			solution2.w = 0.f;
		}
	}
	return vec4x2(solution1, solution2);
}
vec2 polarCoord(vec3 p) {
	p = normalize(p);
	float dxz = length(p.xz);
	float adder = (p.x < 0.f) ? 0.5f : 0.f;
	return vec2((atan(p.z / p.x) * 0.5f / PI + 0.25f + adder), atan(p.y / dxz) / PI + 0.5f);
}

float depthFunc(vec3 p) {
	return texture(map, polarCoord(p)).b;
}

void main() {
	vec3 rayDiraction = normalize(cameraForward / tan(cameraFov * 0.5f / 180.f * 3.1415f) + cameraRight * fragPos.x + cameraUp * fragPos.y);

	vec3 color = lightColor * pow(max(dot(rayDiraction, lightDir), 0.f), 1000.0);
	vec4x2 sphereSolution = rayCastSphere(cameraPosition, rayDiraction, spherePos, sphereRadius);

	vec3 rayPos = vec3(0.f);
	float collided = 1.f;
	if (sphereSolution.v1.w > 0.5f) {
		rayPos = sphereSolution.v1.xyz;
	} else if (sphereSolution.v2.w > 0.5f) {
		rayPos = cameraPosition;
	} else {
		collided = 0.f;
	}

	for (int i = 0; i < 100; i++) {
		float dst = length(rayPos - spherePos) - sphereRadius;
		float h = dst + depthFunc(rayPos - spherePos);
		if (h <= 0.0001f) {
			break;
		}
		if (length(rayPos - spherePos) > sphereRadius + 0.001f) {
			collided = 0.f;
			break;
		}
		rayPos += rayDiraction * h * 0.75f;
	}

	vec3 surfaceColor = texture(tex, polarCoord(rayPos - spherePos)).rgb;
	vec2 g = texture(map, polarCoord(rayPos - spherePos)).rg * 2.f - 1.f;
	vec3 n = vec3(g.x, sqrt(1.f - g.x * g.x - g.y * g.y), g.y);
	vec3 yt = normalize(rayPos - spherePos);
	vec3 xt = normalize(cross(yt, vec3(0.f, 1.f, 0.f)));
	vec3 zt = normalize(cross(xt, yt));
	mat3 trn = mat3(
		xt.x, yt.x, zt.x,
		xt.y, yt.y, zt.y,
		xt.z, yt.z, zt.z
	);
	vec3 normal = n * trn;

	surfaceColor *= max(dot(lightDir, normal), 0.f);

	color = mix(color, surfaceColor, collided);
	
	fragColor = color + (rand(fragPos) - 0.5f) / 255.f;
}