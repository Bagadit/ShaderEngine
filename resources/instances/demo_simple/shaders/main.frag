#version 460 core

layout (location = 3) uniform float time;

out vec3 fragColor;

in vec2 fragPos;

vec3 gradient(float encount)
{
	float pos = max(encount, 0.0f);
	vec3 color = vec3(0.97f - 1.6f * pow(abs(pos - 0.8f), 2.2f),
					  0.97f - 2.2f * pow(abs(pos - 0.85f), 2.4f),
					  1.0f - 5.0f * pow(abs(pos - 1.0f), 3.0f));
	color.x = max(min(color.x, 1.0f), 0.0f);
	color.y = max(min(color.y, 1.0f), 0.0f);
	color.z = max(min(color.z, 1.0f), 0.0f);
	return color;
}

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

vec3 gradientVec(vec3 co)
{
	int v = int(floor(rand(co) * 6.0f));

	switch(v)
	{
		case 0: return vec3(1.0f, 0.0f, 0.0f);
		case 1: return vec3(-1.0f, 0.0f, 0.0f);
		case 2: return vec3(0.0f, 1.0f, 0.0f);
		case 3: return vec3(0.0f, -1.0f, 0.0f);
		case 4: return vec3(0.0f, 0.0f, 1.0f);
		default: return vec3(0.0f, 0.0f, -1.0f);
	}
}

float mixSmooth(float a, float b, float t)
{
	return mix(a, b, t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f));
	//return mix(a, b, (1.0f - cos(t * acos(-1))) / 2.0f);
	//return mix(a, b, -2.0f * t * t * t + 3.0f * t * t);
}

float perlinNoise(vec3 pos, vec3 size)
{
    vec3 scaledPos = pos / size;

	vec3 vert000 = floor(scaledPos);
	vec3 vertX00 = floor(scaledPos + vec3(1.f, 0.f, 0.f));
	vec3 vert0Y0 = floor(scaledPos + vec3(0.f, 1.f, 0.f));
	vec3 vertXY0 = floor(scaledPos + vec3(1.f, 1.f, 0.f));
	vec3 vert00Z = floor(scaledPos + vec3(0.f, 0.f, 1.f));
	vec3 vertX0Z = floor(scaledPos + vec3(1.f, 0.f, 1.f));
	vec3 vert0YZ = floor(scaledPos + vec3(0.f, 1.f, 1.f));
	vec3 vertXYZ = floor(scaledPos + vec3(1.f, 1.f, 1.f));

	float pg000 = dot(gradientVec(fract(vert000 * size) / size), scaledPos - vert000);
	float pgX00 = dot(gradientVec(fract(vertX00 * size) / size), scaledPos - vertX00);
	float pg0Y0 = dot(gradientVec(fract(vert0Y0 * size) / size), scaledPos - vert0Y0);
	float pgXY0 = dot(gradientVec(fract(vertXY0 * size) / size), scaledPos - vertXY0);
	float pg00Z = dot(gradientVec(fract(vert00Z * size) / size), scaledPos - vert00Z);
	float pgX0Z = dot(gradientVec(fract(vertX0Z * size) / size), scaledPos - vertX0Z);
	float pg0YZ = dot(gradientVec(fract(vert0YZ * size) / size), scaledPos - vert0YZ);
	float pgXYZ = dot(gradientVec(fract(vertXYZ * size) / size), scaledPos - vertXYZ);

	vec3 offset = vec3(
		(scaledPos.x - vert000.x),
		(scaledPos.y - vert000.y),
		(scaledPos.z - vert000.z));

	float mix000_X00 = mixSmooth(pg000, pgX00, offset.x);
	float mix0Y0_XY0 = mixSmooth(pg0Y0, pgXY0, offset.x);
	float mix00Z_X0Z = mixSmooth(pg00Z, pgX0Z, offset.x);
	float mix0YZ_XYZ = mixSmooth(pg0YZ, pgXYZ, offset.x);

	float mix00_Y0 = mixSmooth(mix000_X00, mix0Y0_XY0, offset.y);
	float mix0Z_YZ = mixSmooth(mix00Z_X0Z, mix0YZ_XYZ, offset.y);

	float mix0_Z = mixSmooth(mix00_Y0, mix0Z_YZ, offset.z);

	return mix0_Z * 0.8f + 0.5f;
}

float perlinNoiseCycle(vec3 pos, vec3 stSize, float fade, int octaves)
{
	vec3 size = stSize;
	float amplitude = 1.0f;
	float result = 0.0f;
	float control = 0.0f;

	for (int oct = 0; oct < octaves; oct++)
	{
		result += perlinNoise(pos, size) * amplitude;
		control += amplitude;
		amplitude *= fade;
		size *= 0.5f;
	}

	return result / control;
}

const float flameSize = 0.2f;
const float flameShiftUp = 0.5f;
const float flameHeight = 0.7f;
const float flameChanging = 0.3f;
const float flameSpeedUp = 1.5f;

void main()
{
	vec2 posChange = vec2(fragPos.x, sqrt(fragPos.y + 1.15f));
	posChange.y -= time * flameSpeedUp;
	
	float value = perlinNoiseCycle(vec3(posChange, time * flameChanging), vec3(flameSize), 0.5f, 3);
	vec3 color = gradient((value - (fragPos.y + 1.0f - flameShiftUp) * 0.5f / flameHeight));
	fragColor = color;
}