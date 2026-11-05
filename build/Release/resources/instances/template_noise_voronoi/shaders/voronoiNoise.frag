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

float voronoiNoise(vec2 pos, vec2 size) {
	vec2 spos = pos / size;

	float minDst = 2.f;
	for (int y = -1; y <= 1; y++) {
		for (int x = -1; x <= 1; x++) {
			vec2 foffpos = fract(pos + vec2(float(x), float(y)) * size) / size;
			vec2 offpos = spos + vec2(float(x), float(y));
			vec2 pixpos = floor(offpos);
			vec2 fpixpos = floor(foffpos);
			vec2 seedpos = vec2(rand(fpixpos + 0.4961), rand(fpixpos + 0.6924));
			seedpos += pixpos;
			minDst = min(minDst, length(spos - seedpos));
		}
	}
	return minDst;
}
float voronoiNoiseCycle(vec2 pos, vec2 stSize, float fade, int octaves)
{
	vec2 size = stSize;
	float amplitude = 1.0f;
	float result = 0.0f;
	float control = 0.0f;

	for (int oct = 0; oct < octaves; oct++)
	{
		result += voronoiNoise(pos, size) * amplitude;
		control += amplitude;
		amplitude *= fade;
		size *= 0.5f;
	}

	return result / control;
}

float voronoiNoise(vec3 pos, vec3 size) {
	vec3 spos = pos / size;

	float minDst = 2.f;
	for (int y = -1; y <= 1; y++) {
		for (int z = -1; z <= 1; z++) {
			for (int x = -1; x <= 1; x++) {
				vec3 foffpos = fract(pos + vec3(float(x), float(y), float(z)) * size) / size;
				vec3 offpos = spos + vec3(float(x), float(y), float(z));
				vec3 pixpos = floor(offpos);
				vec3 fpixpos = floor(foffpos);
				vec3 seedpos = vec3(rand(fpixpos + 0.1358f), rand(fpixpos + 0.7845f), rand(fpixpos + 0.9241f));
				seedpos += pixpos;
				minDst = min(minDst, length(spos - seedpos));
			}
		}
	}
	return minDst;
}
float voronoiNoiseCycle(vec3 pos, vec3 stSize, float fade, int octaves)
{
	vec3 size = stSize;
	float amplitude = 1.0f;
	float result = 0.0f;
	float control = 0.0f;

	for (int oct = 0; oct < octaves; oct++)
	{
		result += voronoiNoise(pos, size) * amplitude;
		control += amplitude;
		amplitude *= fade;
		size *= 0.5f;
	}

	return result / control;
}

void main() {
	//fragColor = 1.f - voronoiNoiseCycle(texPos, vec2(0.25f), 0.5f, 10);
	fragColor = 1.f - voronoiNoiseCycle(vec3(texPos, time * 0.1f), vec3(0.25f), 0.5f, 10);
}