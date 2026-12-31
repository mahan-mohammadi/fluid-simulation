#version 450

layout(location = 0) in vec3 inViewPos;
layout(location = 1) in float inRadius;

layout(push_constant) uniform PushConstants {
    mat4 view;
    mat4 proj;
    vec4 params; // x = particleRadius, y = nearPlane, z = farPlane, w = unused
} pc;

layout(location = 0) out float outLinearDepth;

void main() {
    vec2 coord = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(coord, coord);
    if (r2 > 1.0) {
        discard;
    }

    // Reconstruct view-space sphere normal (point-sprite Y is flipped in Vulkan)
    float z = sqrt(1.0 - r2);
    vec3 normal = vec3(coord.x, -coord.y, z);

    vec3 spherePos = inViewPos + normal * inRadius;
    vec4 clipPos = pc.proj * vec4(spherePos, 1.0);
    gl_FragDepth = clipPos.z / clipPos.w;

    // Linear positive view-space depth
    outLinearDepth = -spherePos.z;
}
