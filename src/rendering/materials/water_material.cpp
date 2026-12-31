#include "rendering/materials/water_material.hpp"

#include <algorithm>
#include <cmath>

namespace aqua::rendering {

WaterMaterial::WaterMaterial(WaterPreset preset) {
    apply_preset(preset);
}

f32 WaterMaterial::compute_f0(f32 ior) noexcept {
    const f32 ratio = (ior - 1.0f) / (ior + 1.0f);
    return ratio * ratio;
}

void WaterMaterial::apply_preset(WaterPreset preset) {
    preset_ = preset;
    switch (preset) {
        case WaterPreset::CrystalClear:
            ior_ = 1.333f;
            roughness_ = 0.02f;
            reflectivity_ = 1.0f;
            absorption_ = Vec3(0.24f, 0.06f, 0.025f);
            absorption_scale_ = 0.75f;
            deep_color_ = Vec3(0.02f, 0.14f, 0.24f);
            shallow_color_ = Vec3(0.32f, 0.78f, 0.88f);
            sss_intensity_ = 0.45f;
            refraction_distortion_ = 0.04f;
            foam_threshold_ = 0.65f;
            foam_intensity_ = 0.7f;
            caustics_intensity_ = 0.9f;
            caustics_scale_ = 2.0f;
            underwater_fog_color_ = Vec3(0.04f, 0.24f, 0.34f);
            underwater_fog_density_ = 0.09f;
            break;

        case WaterPreset::TropicalOcean:
            ior_ = 1.333f;
            roughness_ = 0.04f;
            reflectivity_ = 1.0f;
            absorption_ = Vec3(0.42f, 0.09f, 0.04f);
            absorption_scale_ = 1.0f;
            deep_color_ = Vec3(0.01f, 0.07f, 0.14f);
            shallow_color_ = Vec3(0.12f, 0.58f, 0.68f);
            sss_intensity_ = 0.35f;
            refraction_distortion_ = 0.035f;
            foam_threshold_ = 0.55f;
            foam_intensity_ = 0.85f;
            caustics_intensity_ = 0.65f;
            caustics_scale_ = 1.8f;
            underwater_fog_color_ = Vec3(0.02f, 0.14f, 0.22f);
            underwater_fog_density_ = 0.18f;
            break;

        case WaterPreset::DeepSea:
            ior_ = 1.338f;
            roughness_ = 0.08f;
            reflectivity_ = 0.95f;
            absorption_ = Vec3(0.68f, 0.24f, 0.10f);
            absorption_scale_ = 1.45f;
            deep_color_ = Vec3(0.005f, 0.025f, 0.06f);
            shallow_color_ = Vec3(0.03f, 0.16f, 0.26f);
            sss_intensity_ = 0.2f;
            refraction_distortion_ = 0.025f;
            foam_threshold_ = 0.45f;
            foam_intensity_ = 0.95f;
            caustics_intensity_ = 0.35f;
            caustics_scale_ = 1.4f;
            underwater_fog_color_ = Vec3(0.008f, 0.04f, 0.09f);
            underwater_fog_density_ = 0.34f;
            break;

        case WaterPreset::EmeraldPool:
            ior_ = 1.333f;
            roughness_ = 0.03f;
            reflectivity_ = 1.0f;
            absorption_ = Vec3(0.55f, 0.08f, 0.16f);
            absorption_scale_ = 0.9f;
            deep_color_ = Vec3(0.01f, 0.12f, 0.09f);
            shallow_color_ = Vec3(0.14f, 0.68f, 0.52f);
            sss_intensity_ = 0.4f;
            refraction_distortion_ = 0.03f;
            foam_threshold_ = 0.6f;
            foam_intensity_ = 0.75f;
            caustics_intensity_ = 0.8f;
            caustics_scale_ = 2.2f;
            underwater_fog_color_ = Vec3(0.02f, 0.20f, 0.15f);
            underwater_fog_density_ = 0.16f;
            break;

        case WaterPreset::StormyWater:
            ior_ = 1.335f;
            roughness_ = 0.14f;
            reflectivity_ = 0.88f;
            absorption_ = Vec3(0.75f, 0.42f, 0.32f);
            absorption_scale_ = 1.6f;
            deep_color_ = Vec3(0.02f, 0.04f, 0.055f);
            shallow_color_ = Vec3(0.08f, 0.16f, 0.19f);
            sss_intensity_ = 0.15f;
            refraction_distortion_ = 0.045f;
            foam_threshold_ = 0.35f;
            foam_intensity_ = 1.15f;
            caustics_intensity_ = 0.2f;
            caustics_scale_ = 1.2f;
            underwater_fog_color_ = Vec3(0.03f, 0.07f, 0.09f);
            underwater_fog_density_ = 0.42f;
            break;

        case WaterPreset::Custom:
            break;
    }

    fresnel_f0_ = compute_f0(ior_);
}

std::string_view WaterMaterial::preset_name() const noexcept {
    switch (preset_) {
        case WaterPreset::CrystalClear:  return "Crystal Clear";
        case WaterPreset::TropicalOcean: return "Tropical Ocean";
        case WaterPreset::DeepSea:       return "Deep Sea";
        case WaterPreset::EmeraldPool:   return "Emerald Pool";
        case WaterPreset::StormyWater:   return "Stormy Water";
        case WaterPreset::Custom:        return "Custom";
    }
    return "Unknown";
}

void WaterMaterial::set_ior(f32 value) noexcept {
    ior_ = std::clamp(value, 1.0f, 2.5f);
    fresnel_f0_ = compute_f0(ior_);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_roughness(f32 value) noexcept {
    roughness_ = std::clamp(value, 0.001f, 1.0f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_reflectivity(f32 value) noexcept {
    reflectivity_ = std::clamp(value, 0.0f, 1.5f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_absorption(const Vec3& rgb) noexcept {
    absorption_ = glm::max(rgb, Vec3(0.0f));
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_absorption_scale(f32 value) noexcept {
    absorption_scale_ = std::max(value, 0.0f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_deep_color(const Vec3& rgb) noexcept {
    deep_color_ = glm::max(rgb, Vec3(0.0f));
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_shallow_color(const Vec3& rgb) noexcept {
    shallow_color_ = glm::max(rgb, Vec3(0.0f));
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_sss_intensity(f32 value) noexcept {
    sss_intensity_ = std::max(value, 0.0f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_refraction_distortion(f32 value) noexcept {
    refraction_distortion_ = std::clamp(value, 0.0f, 0.2f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_foam_threshold(f32 value) noexcept {
    foam_threshold_ = std::clamp(value, 0.0f, 2.0f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_foam_intensity(f32 value) noexcept {
    foam_intensity_ = std::clamp(value, 0.0f, 2.0f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_caustics_intensity(f32 value) noexcept {
    caustics_intensity_ = std::clamp(value, 0.0f, 2.0f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_caustics_scale(f32 value) noexcept {
    caustics_scale_ = std::clamp(value, 0.1f, 10.0f);
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_underwater_fog_color(const Vec3& rgb) noexcept {
    underwater_fog_color_ = glm::max(rgb, Vec3(0.0f));
    preset_ = WaterPreset::Custom;
}

void WaterMaterial::set_underwater_fog_density(f32 value) noexcept {
    underwater_fog_density_ = std::clamp(value, 0.0f, 5.0f);
    preset_ = WaterPreset::Custom;
}

WaterMaterialGPU WaterMaterial::to_gpu() const noexcept {
    WaterMaterialGPU gpu{};
    gpu.optical_params = Vec4(ior_, fresnel_f0_, roughness_, reflectivity_);
    gpu.absorption = Vec4(absorption_, absorption_scale_);
    gpu.deep_color = Vec4(deep_color_, sss_intensity_);
    gpu.shallow_color = Vec4(shallow_color_, refraction_distortion_);
    gpu.surface_effects = Vec4(foam_threshold_, foam_intensity_, caustics_intensity_, caustics_scale_);
    gpu.underwater_fog = Vec4(underwater_fog_color_, underwater_fog_density_);
    return gpu;
}

} // namespace aqua::rendering
