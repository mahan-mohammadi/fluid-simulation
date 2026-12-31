#version 450

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec3 inColor;

layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    mat4 model;
    vec4 cameraPosAndIsWater; // xyz = camera pos, w = 1.0 water / 0.0 solid
    vec4 lightDirAndIntensity; // xyz = dir to light, w = intensity
} pc;

layout(location = 0) out vec3 outWorldPos;
layout(location = 1) out vec3 outNormal;
layout(location = 2) out vec2 outUV;
layout(location = 3) out vec3 outColor;

void main() {
    vec4 worldPos = pc.model * vec4(inPos, 1.0);
    outWorldPos = worldPos.xyz;
    outNormal = normalize(mat3(pc.model) * inNormal);
    outUV = inUV;
    outColor = inColor;
    gl_Position = pc.viewProj * worldPos;
}
