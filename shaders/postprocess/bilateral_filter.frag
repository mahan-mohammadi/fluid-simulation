#version 450

layout(location = 0) in vec2 inUV;

layout(binding = 0) uniform sampler2D uDepthTex;

layout(push_constant) uniform PushConstants {
    vec2 texelSize;
    vec2 direction;       // (1, 0) horizontal or (0, 1) vertical
    float filterRadius;   // in pixels
    float blurDepthFalloff;
} pc;

layout(location = 0) out float outSmoothedDepth;

void main() {
    float centerDepth = texture(uDepthTex, inUV).r;
    if (centerDepth <= 0.001) {
        outSmoothedDepth = centerDepth;
        return;
    }

    float radius = clamp(pc.filterRadius, 1.0, 16.0);
    float blurScale = 2.0 / radius;

    float sum = 0.0;
    float weightSum = 0.0;

    int halfKernel = int(ceil(radius));
    for (int i = -halfKernel; i <= halfKernel; ++i) {
        vec2 offset = pc.direction * pc.texelSize * float(i);
        float sampleDepth = texture(uDepthTex, inUV + offset).r;
        if (sampleDepth <= 0.001) {
            continue;
        }

        // Spatial Gaussian weight
        float r = float(i) * blurScale;
        float w = exp(-r * r);

        // Range (depth-preserving) Gaussian weight
        float r2 = (sampleDepth - centerDepth) * pc.blurDepthFalloff;
        float g = exp(-r2 * r2);

        float weight = w * g;
        sum += sampleDepth * weight;
        weightSum += weight;
    }

    outSmoothedDepth = (weightSum > 0.0) ? (sum / weightSum) : centerDepth;
}
