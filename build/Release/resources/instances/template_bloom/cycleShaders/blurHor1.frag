#version 460 core

uniform sampler2D bloomSource;

layout (location = 1) uniform float width;

in vec2 texPos;

out vec3 fragColor;

//float weight[] = float[]( 1.f, 0.85f, 0.53f, 0.24f, 0.08f, 0.02f );
//float weight[] = float[]( 1.f, 0.91f, 0.7f, 0.44f, 0.24f, 0.1f );

float weight(int i) {
    float p = float(i);
    return exp(-pow(p * 0.2f, 2));
}

void main() {
    vec3 color = texture(bloomSource, texPos).rgb * weight(0);

    for (int i = 1; i <= 10; i++) {
        float offset = float(i) * 1.5f / width;
        //color = max(color, texture(bloomSource, texPos + vec2(offset, 0.f)).rgb * weight[i]);
        //color = max(color, texture(bloomSource, texPos - vec2(offset, 0.f)).rgb * weight[i]);

        color += texture(bloomSource, texPos + vec2(offset, 0.f)).rgb * weight(i);
        color += texture(bloomSource, texPos - vec2(offset, 0.f)).rgb * weight(i);
    }
    
    fragColor = color;
}