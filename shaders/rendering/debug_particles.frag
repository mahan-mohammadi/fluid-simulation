#version 450

layout(location = 0) in vec3 inColor;
layout(location = 1) in vec3 inWorldPos;
layout(location = 2) in float inScalar;

layout(push_constant) uniform ScientificPushConstants {
    vec4 clipPlane;      // xyz = plane normal, w = plane offset (dot(pos, n) > w is clipped)
    vec4 scalarRange;    // x = minVal, y = maxVal, z = colormapId (0=Viridis,1=Inferno,2=Plasma,3=Coolwarm), w = fieldMode
    vec4 flags;          // x = clipEnabled (0/1), y = useScalarColormap (0/1), z = unused, w = unused
} pc;

layout(location = 0) out vec4 outColor;

vec3 sampleViridis(float t) {
    t = clamp(t, 0.0, 1.0);
    const vec3 c0 = vec3(0.2670, 0.0049, 0.3294);
    const vec3 c1 = vec3(0.2297, 0.3224, 0.5457);
    const vec3 c2 = vec3(0.1276, 0.5669, 0.5506);
    const vec3 c3 = vec3(0.3692, 0.7889, 0.3829);
    const vec3 c4 = vec3(0.9932, 0.9062, 0.1439);
    if (t < 0.25) return mix(c0, c1, t * 4.0);
    if (t < 0.50) return mix(c1, c2, (t - 0.25) * 4.0);
    if (t < 0.75) return mix(c2, c3, (t - 0.50) * 4.0);
    return mix(c3, c4, (t - 0.75) * 4.0);
}

vec3 sampleInferno(float t) {
    t = clamp(t, 0.0, 1.0);
    const vec3 c0 = vec3(0.0015, 0.0005, 0.0139);
    const vec3 c1 = vec3(0.2582, 0.0386, 0.4064);
    const vec3 c2 = vec3(0.5783, 0.1480, 0.4044);
    const vec3 c3 = vec3(0.8650, 0.3168, 0.2261);
    const vec3 c4 = vec3(0.9884, 0.9984, 0.6449);
    if (t < 0.25) return mix(c0, c1, t * 4.0);
    if (t < 0.50) return mix(c1, c2, (t - 0.25) * 4.0);
    if (t < 0.75) return mix(c2, c3, (t - 0.50) * 4.0);
    return mix(c3, c4, (t - 0.75) * 4.0);
}

vec3 samplePlasma(float t) {
    t = clamp(t, 0.0, 1.0);
    const vec3 c0 = vec3(0.0504, 0.0298, 0.5280);
    const vec3 c1 = vec3(0.4176, 0.0006, 0.6584);
    const vec3 c2 = vec3(0.6928, 0.1651, 0.5645);
    const vec3 c3 = vec3(0.8814, 0.3925, 0.3832);
    const vec3 c4 = vec3(0.9400, 0.9752, 0.1313);
    if (t < 0.25) return mix(c0, c1, t * 4.0);
    if (t < 0.50) return mix(c1, c2, (t - 0.25) * 4.0);
    if (t < 0.75) return mix(c2, c3, (t - 0.50) * 4.0);
    return mix(c3, c4, (t - 0.75) * 4.0);
}

vec3 sampleCoolwarm(float t) {
    t = clamp(t, 0.0, 1.0);
    const vec3 c0 = vec3(0.2298, 0.2987, 0.7537);
    const vec3 c1 = vec3(0.4902, 0.6196, 0.9412);
    const vec3 c2 = vec3(0.8650, 0.8650, 0.8650);
    const vec3 c3 = vec3(0.9451, 0.5569, 0.4431);
    const vec3 c4 = vec3(0.7057, 0.0156, 0.1490);
    if (t < 0.25) return mix(c0, c1, t * 4.0);
    if (t < 0.50) return mix(c1, c2, (t - 0.25) * 4.0);
    if (t < 0.75) return mix(c2, c3, (t - 0.50) * 4.0);
    return mix(c3, c4, (t - 0.75) * 4.0);
}

vec3 applyColormap(int cmapId, float t) {
    if (cmapId == 1) return sampleInferno(t);
    if (cmapId == 2) return samplePlasma(t);
    if (cmapId == 3) return sampleCoolwarm(t);
    return sampleViridis(t);
}

void main() {
    if (pc.flags.x > 0.5) {
        if (dot(inWorldPos, pc.clipPlane.xyz) > pc.clipPlane.w) {
            discard;
        }
    }

    vec2 coord = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(coord, coord);
    if (r2 > 1.0) {
        discard;
    }

    vec3 baseColor = inColor;
    if (pc.flags.y > 0.5) {
        float denom = max(pc.scalarRange.y - pc.scalarRange.x, 1e-6);
        float t = clamp((inScalar - pc.scalarRange.x) / denom, 0.0, 1.0);
        baseColor = applyColormap(int(pc.scalarRange.z + 0.5), t);
    }

    float shade = 0.55 + 0.45 * sqrt(1.0 - r2);
    outColor = vec4(baseColor * shade, 1.0);
}
