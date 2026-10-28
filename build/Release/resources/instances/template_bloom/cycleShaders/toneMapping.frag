#version 460 core

uniform sampler2D scene;
uniform sampler2D fBlur1;
uniform sampler2D fBlur2;

layout(location = 1) uniform float scale;
layout(location = 2) uniform float scroll;

in vec2 texPos;

out vec3 fragColor;

vec3 toneMapping(vec3 color, float exposure) {
	return 1.f - exp(-color * exposure);
}
vec3 gammaCorrection(vec3 color, float gamma) {
	return pow(color, vec3(1.f / gamma));
}
vec3 toneOverdrive(vec3 color, float strength) {
    float koef = pow(max(max(color.r, color.g), color.b) + 0.15f, 16) * strength;
    //return color + max( exp(-color / strength), 0.f) * koef;
    return max(color, vec3(koef));
}

void main() {
    vec3 color = texture(scene, texPos).rgb +
        (texture(fBlur1, texPos).rgb * 1.f +
        texture(fBlur2, texPos).rgb * 1.f) * 1.f;
    
    color = toneMapping(color, scale);
    color = toneOverdrive(color, 0.1f);
    color = gammaCorrection(color, exp(scroll * 0.1f));

    fragColor = color;
}