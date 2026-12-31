#pragma once

#include "core/types.hpp"

#include <string>

namespace aqua::rendering {

enum class WaterPreset {
    CrystalClear,
    TropicalOcean,
    DeepSea,
    EmeraldPool,
    StormyWater,
    Custom
};

struct alignas(16) WaterMaterialGPU {
    // x = IOR, y = F0, z = roughness, w = reflectivity
    Vec4 optical_params{1.333f, 0.02f, 0.04f, 1.0f};
    // xyz = Beer-Lambert absorption coefficients (per meter), w = absorption scale
    Vec4 absorption{0.42f, 0.09f, 0.04f, 1.0f};
    // xyz = deep water scatter color, w = subsurface scatter intensity
    Vec4 deep_color{0.01f, 0.07f, 0.14f, 0.35f};
    // xyz = shallow water tint, w = refraction distortion strength
    Vec4 shallow_color{0.12f, 0.58f, 0.68f, 0.035f};
    // x = foam threshold, y = foam intensity, z = caustics intensity, w = caustics scale
    Vec4 surface_effects{0.55f, 0.85f, 0.65f, 1.8f};
    // xyz = underwater fog color, w = underwater fog density
    Vec4 underwater_fog{0.02f, 0.14f, 0.22f, 0.18f};
};

class WaterMaterial {
public:
    WaterMaterial() = default;
    explicit WaterMaterial(WaterPreset preset);

    void apply_preset(WaterPreset preset);

    [[nodiscard]] WaterPreset preset() const noexcept { return preset_; }
    [[nodiscard]] std::string_view preset_name() const noexcept;

    [[nodiscard]] f32 ior() const noexcept { return ior_; }
    [[nodiscard]] f32 fresnel_f0() const noexcept { return fresnel_f0_; }
    [[nodiscard]] f32 roughness() const noexcept { return roughness_; }
    [[nodiscard]] f32 reflectivity() const noexcept { return reflectivity_; }
    [[nodiscard]] Vec3 absorption() const noexcept { return absorption_; }
    [[nodiscard]] f32 absorption_scale() const noexcept { return absorption_scale_; }
    [[nodiscard]] Vec3 deep_color() const noexcept { return deep_color_; }
    [[nodiscard]] Vec3 shallow_color() const noexcept { return shallow_color_; }
    [[nodiscard]] f32 sss_intensity() const noexcept { return sss_intensity_; }
    [[nodiscard]] f32 refraction_distortion() const noexcept { return refraction_distortion_; }
    [[nodiscard]] f32 foam_threshold() const noexcept { return foam_threshold_; }
    [[nodiscard]] f32 foam_intensity() const noexcept { return foam_intensity_; }
    [[nodiscard]] f32 caustics_intensity() const noexcept { return caustics_intensity_; }
    [[nodiscard]] f32 caustics_scale() const noexcept { return caustics_scale_; }
    [[nodiscard]] Vec3 underwater_fog_color() const noexcept { return underwater_fog_color_; }
    [[nodiscard]] f32 underwater_fog_density() const noexcept { return underwater_fog_density_; }

    void set_ior(f32 value) noexcept;
    void set_roughness(f32 value) noexcept;
    void set_reflectivity(f32 value) noexcept;
    void set_absorption(const Vec3& rgb) noexcept;
    void set_absorption_scale(f32 value) noexcept;
    void set_deep_color(const Vec3& rgb) noexcept;
    void set_shallow_color(const Vec3& rgb) noexcept;
    void set_sss_intensity(f32 value) noexcept;
    void set_refraction_distortion(f32 value) noexcept;
    void set_foam_threshold(f32 value) noexcept;
    void set_foam_intensity(f32 value) noexcept;
    void set_caustics_intensity(f32 value) noexcept;
    void set_caustics_scale(f32 value) noexcept;
    void set_underwater_fog_color(const Vec3& rgb) noexcept;
    void set_underwater_fog_density(f32 value) noexcept;

    [[nodiscard]] WaterMaterialGPU to_gpu() const noexcept;

    // Physically based Schlick Fresnel F0 from IOR (air = 1.0)
    [[nodiscard]] static f32 compute_f0(f32 ior) noexcept;

private:
    WaterPreset preset_{WaterPreset::TropicalOcean};

    f32 ior_{1.333f};
    f32 fresnel_f0_{0.02037f};
    f32 roughness_{0.04f};
    f32 reflectivity_{1.0f};

    Vec3 absorption_{0.42f, 0.09f, 0.04f};
    f32 absorption_scale_{1.0f};

    Vec3 deep_color_{0.01f, 0.07f, 0.14f};
    Vec3 shallow_color_{0.12f, 0.58f, 0.68f};
    f32 sss_intensity_{0.35f};
    f32 refraction_distortion_{0.035f};

    f32 foam_threshold_{0.55f};
    f32 foam_intensity_{0.85f};
    f32 caustics_intensity_{0.65f};
    f32 caustics_scale_{1.8f};

    Vec3 underwater_fog_color_{0.02f, 0.14f, 0.22f};
    f32 underwater_fog_density_{0.18f};
};

} // namespace aqua::rendering
