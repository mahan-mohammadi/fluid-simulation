#pragma once

#include "core/types.hpp"

namespace aqua::rendering {

enum class RenderMode : u32 {
    Scientific = 0,
    Presentation = 1
};

struct BloomSettings {
    bool enabled{true};
    f32 threshold{1.15f};
    f32 soft_knee{0.5f};
    f32 intensity{0.35f};
    f32 radius{1.0f};
    u32 mip_levels{5};
};

struct ToneMapSettings {
    f32 exposure{1.0f};
    f32 gamma{2.2f};
    f32 saturation{1.08f};
    f32 contrast{1.04f};
    f32 vignette_intensity{0.22f};
    f32 vignette_smoothness{0.45f};
    f32 chromatic_aberration{0.0025f};
};

struct UnderwaterState {
    bool submerged{false};
    f32 depth{0.0f};
    f32 transition_blend{0.0f}; // 0 = above water, 1 = fully underwater
    f32 caustic_strength{0.85f};
    f32 distortion_amount{0.012f};
    Vec3 tint{0.18f, 0.52f, 0.64f};
};

struct DepthOfFieldSettings {
    bool enabled{false};
    f32 focus_distance{6.0f};
    f32 focus_range{4.0f};
    f32 bokeh_radius{2.0f};
};

struct CameraShakeState {
    f32 trauma{0.0f};
    f32 decay_rate{1.8f};
    f32 max_offset{0.08f};
    f32 max_angle_deg{1.5f};
    f32 frequency{18.0f};
    f32 time{0.0f};

    void add_trauma(f32 amount) noexcept;
    void update(f32 dt) noexcept;
    [[nodiscard]] Vec3 offset() const noexcept;
    [[nodiscard]] f32 roll_radians() const noexcept;
};

struct SecondaryParticleParams {
    bool enable_mist{true};
    bool enable_spray{true};
    bool enable_bubbles{true};
    f32 mist_opacity{0.25f};
    f32 spray_speed_threshold{2.8f};
    f32 bubble_buoyancy{1.6f};
    f32 bubble_lifetime{2.2f};
    f32 particle_size_scale{1.0f};
};

struct alignas(16) PostProcessUniforms {
    // x = threshold, y = soft_knee, z = bloom_intensity, w = exposure
    Vec4 bloom_exposure{1.15f, 0.5f, 0.35f, 1.0f};
    // x = gamma, y = saturation, z = contrast, w = time
    Vec4 color_grading{2.2f, 1.08f, 1.04f, 0.0f};
    // x = vignette_intensity, y = vignette_smoothness, z = chromatic_aberration, w = underwater_blend
    Vec4 lens_effects{0.22f, 0.45f, 0.0025f, 0.0f};
    // xyz = underwater_tint, w = underwater_distortion
    Vec4 underwater{0.18f, 0.52f, 0.64f, 0.012f};
};

class CinematicEffects {
public:
    CinematicEffects() = default;

    void update(f32 dt, bool camera_submerged, f32 submersion_depth) noexcept;

    [[nodiscard]] BloomSettings& bloom() noexcept { return bloom_; }
    [[nodiscard]] const BloomSettings& bloom() const noexcept { return bloom_; }

    [[nodiscard]] ToneMapSettings& tonemap() noexcept { return tonemap_; }
    [[nodiscard]] const ToneMapSettings& tonemap() const noexcept { return tonemap_; }

    [[nodiscard]] UnderwaterState& underwater() noexcept { return underwater_; }
    [[nodiscard]] const UnderwaterState& underwater() const noexcept { return underwater_; }

    [[nodiscard]] DepthOfFieldSettings& dof() noexcept { return dof_; }
    [[nodiscard]] const DepthOfFieldSettings& dof() const noexcept { return dof_; }

    [[nodiscard]] CameraShakeState& shake() noexcept { return shake_; }
    [[nodiscard]] const CameraShakeState& shake() const noexcept { return shake_; }

    [[nodiscard]] SecondaryParticleParams& secondary_particles() noexcept { return secondary_particles_; }
    [[nodiscard]] const SecondaryParticleParams& secondary_particles() const noexcept { return secondary_particles_; }

    [[nodiscard]] RenderMode render_mode() const noexcept { return render_mode_; }
    void set_render_mode(RenderMode mode) noexcept;

    [[nodiscard]] PostProcessUniforms build_uniforms() const noexcept;

private:
    RenderMode render_mode_{RenderMode::Scientific};
    BloomSettings bloom_{};
    ToneMapSettings tonemap_{};
    UnderwaterState underwater_{};
    DepthOfFieldSettings dof_{};
    CameraShakeState shake_{};
    SecondaryParticleParams secondary_particles_{};
    f32 elapsed_time_{0.0f};
};

} // namespace aqua::rendering
