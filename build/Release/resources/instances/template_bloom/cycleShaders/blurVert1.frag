#version 460 core

uniform sampler2D hBlur1;

layout (location = 2) uniform float height;

in vec2 texPos;

out vec3 fragColor;

float weight(int i) {
    float p = float(i);
    return exp(-pow(p * 0.2f, 2));
}

void main() {
    vec3 color = texture(hBlur1, texPos).rgb * weight(0);

    for (int i = 1; i <= 10; i++) {
        float offset = float(i) * 1.f / height;

        color += texture(hBlur1, texPos + vec2(0.f, offset)).rgb * weight(i);
        color += texture(hBlur1, texPos - vec2(0.f, offset)).rgb * weight(i);
    }

    color *= 0.12f;
    
    fragColor = color;
}