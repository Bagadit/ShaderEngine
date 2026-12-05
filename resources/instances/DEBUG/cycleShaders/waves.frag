#version 460 core

uniform sampler2D inversion;

layout (location = 2) uniform float width;
layout (location = 3) uniform float height;
layout (location = 4) uniform float time;
layout (location = 5) uniform float scroll;
layout (location = 6) uniform float scale;
layout (location = 7) uniform float shift;
layout (location = 8) uniform vec2 cursorPosition;

in vec2 texCoord;

out vec4 fragColor;

vec2 makeWaves(vec2 p, float sh, float sc, float t);

//@include "..\include\wavesFunction.glsl"

void main() {
    vec2 offset = vec2(cursorPosition.x, cursorPosition.y);
    float size = exp(scroll * 0.1f);

    if (length(offset - texCoord) > 0.1f * size) {
        fragColor = vec4(texture(inversion, makeWaves(texCoord, shift, scale, time)).rgb, 1.f);
    } else {
        fragColor = vec4(0.f);
    }
}