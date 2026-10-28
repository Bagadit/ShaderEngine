#version 460 core

uniform sampler2D hBlur2;

layout (location = 2) uniform float height;

in vec2 texPos;

out vec3 fragColor;

float weight(int i) {
    float p = float(i);
    return exp(-pow(p * 0.2f, 2));
}

vec3 gammaCorrection(vec3 color, float gamma) {
	return pow(color, vec3(1.f / gamma));
}

void main() {
    vec3 color = texture(hBlur2, texPos).rgb * weight(0);

    for (int i = 1; i <= 10; i++) {
        float offset = float(i) * 2.f / height;

        color += texture(hBlur2, texPos + vec2(0.f, offset)).rgb * weight(i);
        color += texture(hBlur2, texPos - vec2(0.f, offset)).rgb * weight(i);
    }

    color *= 0.11f;

    color = gammaCorrection(color, 1.f);
    
    fragColor = color;
}