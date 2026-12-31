#version 450

layout(location = 0) in vec3 inColor;
layout(location = 0) out vec4 outColor;

void main() {
    vec2 coord = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(coord, coord);
    if (r2 > 1.0) {
        discard;
    }

    float shade = 0.45 + 0.55 * sqrt(1.0 - r2);
    outColor = vec4(inColor * shade, 1.0);
}
