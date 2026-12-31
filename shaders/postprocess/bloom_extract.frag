#version 450

layout(location = 0) in vec2 inUV;

layout(binding = 0) uniform sampler2D uHdrTex;

layout(push_constant) uniform PushConstants {
    float threshold;
    float softKnee;
    float intensity;
    float pad;
} pc;

layout(location = 0) out vec4 outBloom;

void main() {
    vec3 color = texture(uHdrTex, inUV).rgb;
    float brightness = max(color.r, max(color.g, color.b));

    float knee = pc.threshold * pc.softKnee;
    float soft = brightness - pc.threshold + knee;
    soft = clamp(soft, 0.0, 2.0 * knee);
    soft = (soft * soft) / max(4.0 * knee + 1e-5, 1e-5);

    float contribution = max(soft, brightness - pc.threshold);
    contribution /= max(brightness, 1e-5);

    outBloom = vec4(color * max(contribution, 0.0) * pc.intensity, 1.0);
}
