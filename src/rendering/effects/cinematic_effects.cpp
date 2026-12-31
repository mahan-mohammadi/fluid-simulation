#include "rendering/effects/cinematic_effects.hpp"

#include <algorithm>
#include <cmath>

namespace aqua::rendering {

void CameraShakeState::add_trauma(f32 amount) noexcept {
    trauma = std::clamp(trauma + amount, 0.0f, 1.0f);
}

void CameraShakeState::update(f32 dt) noexcept {
    time += dt;
    trauma = std::max(0.0f, trauma - decay_rate * dt);
}

Vec3 CameraShakeState::offset() const noexcept {
    const f32 shake = trauma * trauma;
    if (shake <= 1e-5f) {
        return Vec3(0.0f);
    }
    const f32 t = time * frequency;
    return Vec3(
        std::sin(t * 1.13f) * max_offset * shake,
        std::sin(t * 1.71f + 1.3f) * max_offset * shake,
        std::sin(t * 0.91f + 2.7f) * max_offset * 0.35f * shake
    );
}

f32 CameraShakeState::roll_radians() const noexcept {
    const f32 shake = trauma * trauma;
    const f32 max_rad = glm::radians(max_angle_deg);
    return std::sin(time * frequency * 1.37f + 0.6f) * max_rad * shake;
}

void CinematicEffects::update(f32 dt, bool camera_submerged, f32 submersion_depth) noexcept {
    elapsed_time_ += dt;
    shake_.update(dt);

    underwater_.submerged = camera_submerged;
    underwater_.depth = std::max(0.0f, submersion_depth);

    const f32 target_blend = camera_submerged ? 1.0f : 0.0f;
    const f32 blend_speed = camera_submerged ? 8.0f : 6.0f;
    underwater_.transition_blend += (target_blend - underwater_.transition_blend) *
                                    std::clamp(dt * blend_speed, 0.0f, 1.0f);
}

void CinematicEffects::set_render_mode(RenderMode mode) noexcept {
    render_mode_ = mode;
    if (mode == RenderMode::Scientific) {
        bloom_.enabled = false;
        tonemap_.exposure = 1.0f;
        tonemap_.saturation = 1.0f;
        tonemap_.contrast = 1.0f;
        tonemap_.vignette_intensity = 0.0f;
        tonemap_.chromatic_aberration = 0.0f;
    } else {
        bloom_.enabled = true;
        tonemap_.exposure = 1.0f;
        tonemap_.saturation = 1.08f;
        tonemap_.contrast = 1.04f;
        tonemap_.vignette_intensity = 0.22f;
        tonemap_.chromatic_aberration = 0.0025f;
    }
}

PostProcessUniforms CinematicEffects::build_uniforms() const noexcept {
    PostProcessUniforms u{};
    const bool scientific = (render_mode_ == RenderMode::Scientific);
    u.bloom_exposure = Vec4(
        bloom_.threshold,
        bloom_.soft_knee,
        (!scientific && bloom_.enabled) ? bloom_.intensity : 0.0f,
        scientific ? 1.0f : tonemap_.exposure
    );
    u.color_grading = Vec4(
        tonemap_.gamma,
        scientific ? 1.0f : tonemap_.saturation,
        scientific ? 1.0f : tonemap_.contrast,
        elapsed_time_
    );
    u.lens_effects = Vec4(
        scientific ? 0.0f : tonemap_.vignette_intensity,
        tonemap_.vignette_smoothness,
        scientific ? 0.0f : tonemap_.chromatic_aberration,
        scientific ? 0.0f : underwater_.transition_blend
    );
    u.underwater = Vec4(
        underwater_.tint,
        underwater_.distortion_amount
    );
    return u;
}

} // namespace aqua::rendering
