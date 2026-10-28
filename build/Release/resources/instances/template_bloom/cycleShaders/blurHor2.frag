#version 460 core

uniform sampler2D fBlur1;

layout (location = 1) uniform float width;

in vec2 texPos;

out vec3 fragColor;

float weight(int i) {
    float p = float(i);
    return exp(-pow(p * 0.2f, 2));
}

void main() {
    vec3 color = texture(fBlur1, texPos).rgb * weight(0);

    for (int i = 1; i <= 10; i++) {
        float offset = float(i) * 2.f / width;

        color += texture(fBlur1, texPos + vec2(offset, 0.f)).rgb * weight(i);
        color += texture(fBlur1, texPos - vec2(offset, 0.f)).rgb * weight(i);
    }

    color *= 0.11f;
    
    fragColor = color;
}