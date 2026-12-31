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
    vec4 params; // x = particleRadius, y = viewportHeight, z = fovScale, w = debugMode (1=vel, 2=dens, 3=press, 4=normal)
} pc;

layout(location = 0) out vec3 outColor;

vec3 heatmap(float t) {
    t = clamp(t, 0.0, 1.0);
    vec3 c0 = vec3(0.05, 0.18, 0.65);
    vec3 c1 = vec3(0.08, 0.80, 0.72);
    vec3 c2 = vec3(0.96, 0.88, 0.15);
    vec3 c3 = vec3(0.92, 0.14, 0.12);
    if (t < 0.33) return mix(c0, c1, t / 0.33);
    if (t < 0.66) return mix(c1, c2, (t - 0.33) / 0.33);
    return mix(c2, c3, (t - 0.66) / 0.34);
}

void main() {
    uint idx = gl_VertexIndex;
    Particle p = particles[idx];

    vec4 viewPos = pc.view * vec4(p.position.xyz, 1.0);
    gl_Position = pc.proj * viewPos;

    float dist = max(-viewPos.z, 0.05);
    gl_PointSize = clamp((pc.params.x * pc.params.y * pc.params.z) / dist, 2.0, 64.0);

    int mode = int(pc.params.w + 0.5);
    if (mode == 1) {
        outColor = heatmap(length(p.velocity.xyz) / 8.0);
    } else if (mode == 2) {
        outColor = heatmap((p.density.x - 500.0) / 1000.0);
    } else if (mode == 3) {
        outColor = heatmap(p.density.y / 5000.0);
    } else if (mode == 4) {
        vec3 n = normalize(p.velocity.xyz + vec3(0.0, 1e-4, 0.0));
        outColor = n * 0.5 + 0.5;
    } else {
        outColor = vec3(0.2, 0.75, 0.95);
    }
}
