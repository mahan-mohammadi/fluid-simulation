#version 450

layout(location = 0) in vec3 inWorldPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec3 inColor;

layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    mat4 model;
    vec4 cameraPosAndIsWater;  // xyz = camera pos, w = 1.0 water / 0.0 solid
    vec4 lightDirAndIntensity; // xyz = dir to light, w = intensity
} pc;

layout(location = 0) out vec4 outFragColor;

const float PI = 3.14159265359;

float fresnelSchlick(float cosTheta, float F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 sampleEnvironment(vec3 dir) {
    float t = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 ground = vec3(0.08, 0.09, 0.11);
    vec3 horizon = vec3(0.55, 0.62, 0.70);
    vec3 zenith = vec3(0.22, 0.34, 0.48);
    return (dir.y >= 0.0) ? mix(horizon, zenith, pow(clamp(dir.y, 0.0, 1.0), 0.7))
                          : mix(ground, horizon, clamp(t * 2.0, 0.0, 1.0));
}

float distributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float denom = (NdotH * NdotH * (a2 - 1.0) + 1.0);
    return a2 / max(PI * denom * denom, 1e-5);
}

void main() {
    vec3 N = normalize(inNormal);
    vec3 V = normalize(pc.cameraPosAndIsWater.xyz - inWorldPos);
    if (dot(N, V) < 0.0) N = -N;
    vec3 L = normalize(pc.lightDirAndIntensity.xyz);
    vec3 H = normalize(V + L);

    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.001);
    float intensity = pc.lightDirAndIntensity.w;

    bool isWater = (pc.cameraPosAndIsWater.w > 0.5);
    if (isWater) {
        // Physically grounded water shading (Schlick Fresnel, Beer-Lambert depth tint, GGX spec)
        float F = fresnelSchlick(NdotV, 0.02);
        vec3 R = reflect(-V, N);
        vec3 envRefl = sampleEnvironment(R);

        vec3 sigma = vec3(0.65, 0.22, 0.09);
        float opticalDepth = clamp(1.0 - NdotV, 0.25, 2.0) * 1.6;
        vec3 transmittance = exp(-sigma * opticalDepth);
        vec3 deepWater = vec3(0.010, 0.042, 0.075);
        vec3 bodyColor = mix(deepWater, inColor * 0.65, transmittance);

        // Specular GGX sun/key highlight
        float D = distributionGGX(N, H, 0.045);
        vec3 spec = vec3(1.0, 0.98, 0.95) * (D * F * NdotL * intensity * 1.25);

        vec3 color = mix(bodyColor, envRefl, F * 0.90) + spec;
        // Subtle ACES filmic tone map
        color = (color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14);
        outFragColor = vec4(pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2)), 0.92);
    } else {
        // Solid concrete / steel / glass PBR-lite shading
        vec3 envAmb = sampleEnvironment(N) * 0.35;
        vec3 diff = inColor * (envAmb + NdotL * intensity * 0.85);
        float D = distributionGGX(N, H, 0.55);
        vec3 spec = vec3(0.04) * D * NdotL * intensity;
        vec3 color = diff + spec;
        color = (color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14);
        outFragColor = vec4(pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2)), 1.0);
    }
}
