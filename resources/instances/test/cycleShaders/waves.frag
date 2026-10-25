#version 460 core

uniform sampler2D inversion;

uniform float time;
uniform float width;
uniform float height;
uniform float scroll;
uniform float scale;
uniform float shift;
uniform vec2 cursorPosition;

in vec2 texCoord;

out vec4 fragColor;

void main() {
    vec2 offset = vec2(cursorPosition.x, cursorPosition.y);
    float size = exp(scroll * 0.1f);

    if (length(offset - texCoord) > 0.1f * size) {
        fragColor = vec4(texture(inversion, texCoord + vec2(sin(time + shift * 10.f + texCoord.y * 100.f) * 0.002f * scale, sin(time + texCoord.x * 100.f) * 0.002f * scale)).rgb, 1.f);
    } else {
        fragColor = vec4(0.f);
    }
}