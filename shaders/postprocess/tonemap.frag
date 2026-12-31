#version 450

layout(location = 0) in vec2 inUV;

layout(binding = 0) uniform sampler2D uHdrTex;
layout(binding = 1) uniform sampler2D uBloomTex;

layout(std140, binding = 2) uniform PostProcessUBO {
    vec4 bloomExposure; // x = threshold, y = softKnee, z = bloomIntensity, w = exposure
    vec4 colorGrading;  // x = gamma, y = saturation, z = contrast, w = time
    vec4 lensEffects;   // x = vignetteIntensity, y = vignetteSmoothness, z = chromaticAberration, w = underwaterBlend
    vec4 underwater;    // xyz = underwaterTint, w = underwaterDistortion
} pp;

layout(location = 0) out vec4 outColor;

// ACES filmic tone mapping curve (Narkowicz 2015 fit)
vec3 acesFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec2 uv = inUV;
    vec2 center = uv - 0.5;
    float dist = length(center);

    // Scientific bypass: when vignette, chromatic aberration, bloom, and underwater are all 0
    bool scientificBypass = (pp.lensEffects.x <= 0.0001 &&
                             pp.lensEffects.z <= 0.0001 &&
                             pp.lensEffects.w <= 0.0001 &&
                             pp.bloomExposure.z <= 0.0001);
    if (scientificBypass) {
        vec3 hdr = texture(uHdrTex, uv).rgb * pp.bloomExposure.w;
        vec3 mapped = acesFilm(hdr);
        float invGamma = 1.0 / max(pp.colorGrading.x, 1.0);
        outColor = vec4(pow(mapped, vec3(invGamma)), 1.0);
        return;
    }

    // Subtle underwater screen distortion when camera is submerged
    if (pp.lensEffects.w > 0.001) {
        float wave = sin(uv.y * 28.0 + pp.colorGrading.w * 2.4) * 0.5 +
                     cos(uv.x * 22.0 - pp.colorGrading.w * 1.9) * 0.5;
        uv += vec2(wave, -wave * 0.6) * pp.underwater.w * pp.lensEffects.w;
        uv = clamp(uv, 0.001, 0.999);
    }

    // Subtle radial chromatic aberration
    float ca = pp.lensEffects.z * dist;
    vec2 dir = (dist > 1e-5) ? (center / dist) : vec2(0.0);
    vec3 hdr;
    hdr.r = texture(uHdrTex, clamp(uv + dir * ca, 0.001, 0.999)).r;
    hdr.g = texture(uHdrTex, uv).g;
    hdr.b = texture(uHdrTex, clamp(uv - dir * ca, 0.001, 0.999)).b;

    // Add bloom
    vec3 bloom = texture(uBloomTex, uv).rgb;
    hdr += bloom * pp.bloomExposure.z;

    // Underwater tint blend
    if (pp.lensEffects.w > 0.001) {
        hdr = mix(hdr, hdr * pp.underwater.rgb * 2.2, pp.lensEffects.w * 0.55);
    }

    // Exposure + ACES tone map
    vec3 mapped = acesFilm(hdr * pp.bloomExposure.w);

    // Saturation & contrast grading
    float luma = dot(mapped, vec3(0.2126, 0.7152, 0.0722));
    mapped = mix(vec3(luma), mapped, pp.colorGrading.y);
    mapped = clamp((mapped - 0.5) * pp.colorGrading.z + 0.5, 0.0, 1.0);

    // Vignette
    float vig = smoothstep(
        0.5 + pp.lensEffects.y * 0.5,
        0.5 - pp.lensEffects.y * 0.5,
        dist
    );
    mapped *= mix(1.0, vig, pp.lensEffects.x);

    // Gamma encode
    float invGamma = 1.0 / max(pp.colorGrading.x, 1.0);
    outColor = vec4(pow(mapped, vec3(invGamma)), 1.0);
}
