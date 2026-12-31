#version 450

struct Particle {
    vec4 position; // xyz = world position, w = inverse mass / phase
    vec4 velocity; // xyz = velocity, w = speed
    vec4 density;  // x = density, y = pressure, z = viscosity, w = unused
};

layout(std430, binding = 0) readonly buffer ParticleBuffer {
    Particle particles[];
};

layout(push_constant) uniform PushConstants {
    mat4 view;
    mat4 proj;
    vec4 params; // x = particleRadius, y = viewportHeight, z = fovScale, w = unused
} pc;

layout(location = 0) out vec3 outViewPos;
layout(location = 1) out float outRadius;

void main() {
    uint idx = gl_VertexIndex;
    Particle p = particles[idx];

    vec4 viewPos = pc.view * vec4(p.position.xyz, 1.0);
    outViewPos = viewPos.xyz;
    outRadius = pc.params.x;

    gl_Position = pc.proj * viewPos;
    float dist = max(-viewPos.z, 0.05);
    gl_PointSize = clamp((pc.params.x * pc.params.y * pc.params.z) / dist, 1.0, 128.0);
}
