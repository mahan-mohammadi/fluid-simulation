#version 450

layout(location = 0) in vec2 inUV;

layout(binding = 0) uniform sampler2D uDepthTex;
layout(binding = 1) uniform sampler2D uThicknessTex;
layout(binding = 2) uniform sampler2D uSceneColorTex;
layout(binding = 3) uniform sampler2D uSceneDepthTex;

layout(std140, binding = 4) uniform WaterMaterialUBO {
    vec4 opticalParams;   // x = IOR, y = F0, z = roughness, w = reflectivity
    vec4 absorption;      // xyz = Beer-Lambert RGB, w = scale
    vec4 deepColor;       // xyz = deep water scatter, w = SSS intensity
    vec4 shallowColor;    // xyz = shallow tint, w = refraction distortion
    vec4 surfaceEffects;  // x = foamThreshold, y = foamIntensity, z = causticsIntensity, w = causticsScale
    vec4 underwaterFog;   // xyz = fog color, w = fog density
} mat;

layout(push_constant) uniform PushConstants {
    mat4 invProj;
    mat4 invView;
    vec4 lightDir;    // xyz = normalized sun direction, w = sun intensity
    vec4 cameraPos;   // xyz = world camera pos, w = time
    vec4 texelSize;   // xy = 1 / resolution, z = nearPlane, w = farPlane
    vec4 scalarViz;   // x = scalarOverlayEnabled (0/1), y = colormapId (0=Viridis,1=Inferno,2=Plasma,3=Coolwarm), z = minVal, w = maxVal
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

vec3 applySurfaceColormap(int cmapId, float t) {
    if (cmapId == 1) return sampleInferno(t);
    if (cmapId == 2) return samplePlasma(t);
    if (cmapId == 3) return sampleCoolwarm(t);
    return sampleViridis(t);
}

vec3 reconstructViewPos(vec2 uv, float linearDepth) {
    vec4 clip = vec4(uv * 2.0 - 1.0, 1.0, 1.0);
    vec4 view = pc.invProj * clip;
    vec3 ray = view.xyz / view.w;
    return ray * (linearDepth / max(-ray.z, 1e-4));
}

vec3 reconstructNormal(vec2 uv, float centerDepth) {
    vec2 dx = vec2(pc.texelSize.x, 0.0);
    vec2 dy = vec2(0.0, pc.texelSize.y);

    float dL = texture(uDepthTex, uv - dx).r;
    float dR = texture(uDepthTex, uv + dx).r;
    float dD = texture(uDepthTex, uv - dy).r;
    float dU = texture(uDepthTex, uv + dy).r;

    vec3 pC = reconstructViewPos(uv, centerDepth);
    vec3 ddx = (abs(dR - centerDepth) < abs(centerDepth - dL))
        ? (reconstructViewPos(uv + dx, dR) - pC)
        : (pC - reconstructViewPos(uv - dx, dL));
    vec3 ddy = (abs(dU - centerDepth) < abs(centerDepth - dD))
        ? (reconstructViewPos(uv + dy, dU) - pC)
        : (pC - reconstructViewPos(uv - dy, dD));

    return normalize(cross(ddx, ddy));
}

float fresnelSchlick(float cosTheta, float f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// Procedural animated sky gradient for reflections
vec3 sampleSky(vec3 dir, vec3 sunDir) {
    float h = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 horizon = vec3(0.68, 0.80, 0.92);
    vec3 zenith  = vec3(0.14, 0.34, 0.68);
    vec3 sky = mix(horizon, zenith, pow(h, 0.7));
    float sun = max(dot(dir, sunDir), 0.0);
    sky += vec3(1.0, 0.92, 0.78) * pow(sun, 180.0) * 1.8;
    sky += vec3(1.0, 0.85, 0.65) * pow(sun, 12.0) * 0.15;
    return sky;
}

// Cheap procedural caustic pattern from world XZ coordinates
float causticPattern(vec2 p, float t) {
    float a = sin(p.x * 2.1 + t * 1.3) * cos(p.y * 1.9 - t * 1.1);
    float b = sin((p.x + p.y) * 1.6 - t * 0.9) * cos((p.x - p.y) * 1.4 + t * 1.2);
    return pow(clamp((a + b) * 0.5 + 0.5, 0.0, 1.0), 4.0);
}

void main() {
    float depth = texture(uDepthTex, inUV).r;
    if (depth <= 0.001 || depth > pc.texelSize.w) {
        outColor = texture(uSceneColorTex, inUV);
        return;
    }

    vec3 viewPos = reconstructViewPos(inUV, depth);
    vec3 viewNormal = reconstructNormal(inUV, depth);
    vec3 worldNormal = normalize(mat3(pc.invView) * viewNormal);
    vec3 worldPos = (pc.invView * vec4(viewPos, 1.0)).xyz;
    vec3 viewDir = normalize(pc.cameraPos.xyz - worldPos);
    vec3 sunDir = normalize(pc.lightDir.xyz);

    float thickness = max(texture(uThicknessTex, inUV).r, 0.0);

    // Fresnel reflectance
    float nDotV = max(dot(worldNormal, viewDir), 0.0);
    float fresnel = fresnelSchlick(nDotV, mat.opticalParams.y) * mat.opticalParams.w;
    fresnel = clamp(fresnel, 0.0, 1.0);

    // Refracted background sample with Beer-Lambert absorption
    vec2 refractUV = clamp(inUV + viewNormal.xy * mat.shallowColor.w, 0.001, 0.999);
    vec3 sceneColor = texture(uSceneColorTex, refractUV).rgb;
    vec3 transmittance = exp(-mat.absorption.rgb * mat.absorption.w * thickness);
    vec3 waterTint = mix(mat.shallowColor.rgb, mat.deepColor.rgb, clamp(thickness * 0.65, 0.0, 1.0));
    vec3 refracted = sceneColor * transmittance + waterTint * (1.0 - transmittance);

    // Caustics modulated onto shallow refracted floor
    float caustics = causticPattern(worldPos.xz * mat.surfaceEffects.w, pc.cameraPos.w);
    refracted += vec3(0.75, 0.92, 1.0) * caustics * mat.surfaceEffects.z * transmittance * 0.35;

    // Reflection + sun specular (GGX-inspired tight lobe)
    vec3 reflectDir = reflect(-viewDir, worldNormal);
    vec3 reflected = sampleSky(reflectDir, sunDir);

    vec3 halfVec = normalize(sunDir + viewDir);
    float nDotH = max(dot(worldNormal, halfVec), 0.0);
    float shininess = mix(240.0, 18.0, clamp(mat.opticalParams.z, 0.0, 1.0));
    float spec = pow(nDotH, shininess) * pc.lightDir.w;
    vec3 specular = vec3(1.0, 0.96, 0.88) * spec;

    // Subsurface scattering Approximation on thin crests
    float sss = pow(clamp(dot(viewDir, -sunDir + worldNormal * 0.6), 0.0, 1.0), 3.0);
    vec3 sssColor = mat.shallowColor.rgb * sss * mat.deepColor.w * exp(-thickness * 0.4);

    // Foam on thin, agitated edges
    float foamMask = smoothstep(mat.surfaceEffects.x + 0.25, mat.surfaceEffects.x - 0.15, thickness);
    float slope = 1.0 - clamp(worldNormal.y, 0.0, 1.0);
    foamMask = clamp(foamMask * 0.6 + slope * 0.55, 0.0, 1.0) * mat.surfaceEffects.y;
    vec3 foamColor = vec3(0.92, 0.96, 0.98);

    // Final composite
    vec3 color = mix(refracted, reflected, fresnel) + specular + sssColor;
    color = mix(color, foamColor, clamp(foamMask * 0.65, 0.0, 1.0));

    // Scientific scalar colormap overlay on the reconstructed continuous fluid surface
    if (pc.scalarViz.x > 0.5) {
        float denom = max(pc.scalarViz.w - pc.scalarViz.z, 1e-6);
        float t = clamp((thickness - pc.scalarViz.z) / denom, 0.0, 1.0);
        vec3 mapped = applySurfaceColormap(int(pc.scalarViz.y + 0.5), t);
        float ndl = 0.35 + 0.65 * max(dot(worldNormal, sunDir), 0.0);
        color = mapped * ndl + specular * 0.25;
    }

    // Underwater exponential fog when viewing deep volumes
    float fogFactor = 1.0 - exp(-mat.underwaterFog.w * thickness * 0.5);
    color = mix(color, mat.underwaterFog.rgb, clamp(fogFactor, 0.0, 0.6));

    outColor = vec4(color, 1.0);
}
