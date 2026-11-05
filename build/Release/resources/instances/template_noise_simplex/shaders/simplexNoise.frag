#version 460 core

layout (location = 2) uniform float time;

in vec2 texPos;

out float fragColor;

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

float mixSmooth(float a, float b, float t)
{
	return mix(a, b, t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f));
	//return mix(a, b, (1.0f - cos(t * acos(-1))) / 2.0f);
	//return mix(a, b, -2.0f * t * t * t + 3.0f * t * t);
	//return mix(a, b, t);
}

float simplexNoise(vec3 pos, vec3 size)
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

	float pg000 = rand(fract(vert000 * size) / size);
	float pgX00 = rand(fract(vertX00 * size) / size);
	float pg0Y0 = rand(fract(vert0Y0 * size) / size);
	float pgXY0 = rand(fract(vertXY0 * size) / size);
	float pg00Z = rand(fract(vert00Z * size) / size);
	float pgX0Z = rand(fract(vertX0Z * size) / size);
	float pg0YZ = rand(fract(vert0YZ * size) / size);
	float pgXYZ = rand(fract(vertXYZ * size) / size);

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

	return mix0_Z;
}

float simplexNoiseCycle(vec3 pos, vec3 stSize, float fade, int octaves)
{
	vec3 size = stSize;
	float amplitude = 1.0f;
	float result = 0.0f;
	float control = 0.0f;

	for (int oct = 0; oct < octaves; oct++)
	{
		result += simplexNoise(pos, size) * amplitude;
		control += amplitude;
		amplitude *= fade;
		size *= 0.5f;
	}

	return result / control;
}

void main() {
	fragColor = simplexNoiseCycle(vec3(texPos + time * 0.1f, time * 0.1f), vec3(0.125f), 0.5f, 10);
}