#version 450

struct Particle {
    vec4 position;
    vec4 velocity;
    vec4 density;
};

layout(std430, binding = 0) readonly buffer ParticleBuffer {
    Particle particles[];
};

layout(push_constant) uniform PushConstants {
    mat4 view;
    mat4 proj;
    vec4 params; // x = particleRadius, y = viewportHeight, z = fovScale, w = thicknessScale
} pc;

layout(location = 0) out float outRadius;
layout(location = 1) out float outScale;

void main() {
    uint idx = gl_VertexIndex;
    Particle p = particles[idx];

    vec4 viewPos = pc.view * vec4(p.position.xyz, 1.0);
    gl_Position = pc.proj * viewPos;

    float radius = pc.params.x * 1.45;
    float dist = max(-viewPos.z, 0.05);
    gl_PointSize = clamp((radius * pc.params.y * pc.params.z) / dist, 1.0, 128.0);

    outRadius = radius;
    outScale = pc.params.w;
}
