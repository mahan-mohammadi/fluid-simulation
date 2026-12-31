#version 450

layout(location = 0) in float inRadius;
layout(location = 1) in float inScale;

layout(location = 0) out float outThickness;

void main() {
    vec2 coord = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(coord, coord);
    if (r2 > 1.0) {
        discard;
    }

    // Soft sphere-chord thickness for additive blending
    float chord = 2.0 * sqrt(1.0 - r2);
    float falloff = exp(-2.2 * r2);
    outThickness = chord * falloff * inRadius * inScale;
}
