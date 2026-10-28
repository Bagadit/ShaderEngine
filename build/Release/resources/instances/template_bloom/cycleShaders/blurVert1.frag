#version 460 core

uniform sampler2D hBlur1;

layout (location = 2) uniform float height;

in vec2 texPos;

out vec3 fragColor;

//float weight[] = float[]( 1.f, 0.85f, 0.53f, 0.24f, 0.08f, 0.02f );
//float weight[] = float[]( 1.f, 0.91f, 0.7f, 0.44f, 0.24f, 0.1f );

float weight(int i) {
    float p = float(i);
    return exp(-pow(p * 0.2f, 2));
}

vec3 toneMapping(vec3 color, float exposure) {
	return 1.f - exp(-color * exposure);
}

vec3 gammaCorrection(vec3 color, float gamma) {
	return pow(color, vec3(1.f / gamma));
}

void main() {
    vec3 color = texture(hBlur1, texPos).rgb * weight(0);

    for (int i = 1; i <= 10; i++) {
        float offset = float(i) * 1.5f / height;
        //color = max(color, texture(hBlur1, texPos + vec2(0.f, offset)).rgb * weight[i]);
        //color = max(color, texture(hBlur1, texPos - vec2(0.f, offset)).rgb * weight[i]);

        color += texture(hBlur1, texPos + vec2(0.f, offset)).rgb * weight(i);
        color += texture(hBlur1, texPos - vec2(0.f, offset)).rgb * weight(i);
    }

    color = toneMapping(color, 1.f);
    color = gammaCorrection(color, 0.5f);
    
    fragColor = color;
}