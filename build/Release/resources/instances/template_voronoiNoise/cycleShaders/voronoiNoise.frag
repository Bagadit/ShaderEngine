#version 460 core

layout (location = 2) uniform float time;

in vec2 texPos;

out float noise;

highp float rand(vec3 co)
{
    highp float a = 12.9898;
    highp float b = 78.233;
    highp float c = 43758.5453;
    highp float dt= dot(vec2(dot(co.xz ,vec2(a,b)), dot(co.yz ,vec2(a,b))) ,vec2(a,b));
    highp float sn= mod(dt,3.14);
    return fract(sin(sn) * c);
}

vec2 pixilize(vec2 pos)
{
	return vec2(floor(pos.x), floor(pos.y));
}

float voronoiNoise(vec2 pos, vec2 size, float seed) {
	vec2 spos = pos / size;

	float minDst = 2.f;
	for (int y = -1; y <= 1; y++) {
		for (int x = -1; x <= 1; x++) {
			vec2 foffpos = fract(pos + vec2(float(x), float(y)) * size) / size;
			vec2 offpos = spos + vec2(float(x), float(y));
			vec2 pixpos = floor(offpos);
			vec2 fpixpos = floor(foffpos);
			vec2 seedpos = vec2(rand(vec3(fpixpos.x, fpixpos.y, seed)), rand(vec3(fpixpos.x, fpixpos.y, seed + 1.f)));
			//seedpos = vec2(sin(time * seedpos.y + seedpos.x), sin(time * seedpos.x + seedpos.y)) * 0.5f + 0.5f;	//removable amazing animation
			seedpos += pixpos;
			minDst = min(minDst, length(spos - seedpos));
		}
	}
	return minDst;
}

void main() {
	noise = voronoiNoise(texPos, vec2(0.1f), 0.f);
}