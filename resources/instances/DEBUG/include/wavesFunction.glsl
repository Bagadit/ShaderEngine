vec2 makeWaves(vec2 p, float sh, float sc, float t) {
    return p + vec2(sin(t + sh * 10.f + p.y * 100.f) * 0.002f * sc, sin(t + p.x * 100.f) * 0.002f * sc);
}