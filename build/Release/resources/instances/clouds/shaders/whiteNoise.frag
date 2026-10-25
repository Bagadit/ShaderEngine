#version 460 core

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

void main() {
	noise = rand(vec3(texPos, 0.f));
}