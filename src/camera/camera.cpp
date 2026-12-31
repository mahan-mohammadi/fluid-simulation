#include "camera/camera.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace aqua {

namespace {
constexpr f32 kMaxPitch = 1.50f;
constexpr f32 kMinDistance = 0.4f;
constexpr f32 kMaxDistance = 80.0f;

f32 ease_in_out_cubic(f32 t) {
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}
} // namespace

Camera::Camera() {
    sync_orbit_from_position();
}

void Camera::update(f32 dt) {
    if (dt <= 0.0f) {
        return;
    }

    if (m_transitioning) {
        m_transition_time += dt;
        const f32 raw_t = std::clamp(m_transition_time / std::max(m_transition_duration, 0.001f), 0.0f, 1.0f);
        const f32 t = ease_in_out_cubic(raw_t);
        m_position = glm::mix(m_trans_start_pos, m_trans_end_pos, t);
        m_target = glm::mix(m_trans_start_target, m_trans_end_target, t);
        m_fov_deg = glm::mix(m_trans_start_fov, m_trans_end_fov, t);
        sync_orbit_from_position();
        if (raw_t >= 1.0f) {
            m_transitioning = false;
        }
    } else if (m_mode == CameraMode::Cinematic) {
        m_yaw += m_cinematic_yaw_speed * dt;
        sync_position_from_orbit();
    }

    if (m_shake_time < m_shake_duration && m_shake_duration > 0.0f) {
        m_shake_time += dt;
        const f32 decay = 1.0f - std::clamp(m_shake_time / m_shake_duration, 0.0f, 1.0f);
        const f32 amp = m_shake_intensity * decay * decay;
        m_shake_offset.x = std::sin(m_shake_time * 47.0f) * amp;
        m_shake_offset.y = std::cos(m_shake_time * 61.0f) * amp;
        m_shake_offset.z = std::sin(m_shake_time * 37.0f) * amp * 0.5f;
    } else {
        m_shake_offset = Vec3{0.0f};
    }
}

void Camera::set_clip_planes(f32 near_plane, f32 far_plane) noexcept {
    m_near = std::max(near_plane, 0.001f);
    m_far = std::max(far_plane, m_near + 1.0f);
}

void Camera::set_fov(f32 fov_deg) noexcept {
    m_fov_deg = std::clamp(fov_deg, 15.0f, 110.0f);
}

void Camera::set_position_target(const Vec3& position, const Vec3& target) {
    m_position = position;
    m_target = target;
    m_transitioning = false;
    sync_orbit_from_position();
}

void Camera::set_orbit(const Vec3& target, f32 distance, f32 yaw_rad, f32 pitch_rad) {
    m_target = target;
    m_distance = std::clamp(distance, kMinDistance, kMaxDistance);
    m_yaw = yaw_rad;
    m_pitch = std::clamp(pitch_rad, -kMaxPitch, kMaxPitch);
    m_transitioning = false;
    sync_position_from_orbit();
}

void Camera::orbit(f32 delta_yaw, f32 delta_pitch) {
    m_transitioning = false;
    m_yaw += delta_yaw;
    m_pitch = std::clamp(m_pitch + delta_pitch, -kMaxPitch, kMaxPitch);
    sync_position_from_orbit();
}

void Camera::zoom(f32 delta_distance) {
    m_transitioning = false;
    m_distance = std::clamp(m_distance + delta_distance, kMinDistance, kMaxDistance);
    sync_position_from_orbit();
}

void Camera::pan(f32 delta_right, f32 delta_up) {
    m_transitioning = false;
    const Vec3 offset = right() * delta_right + up() * delta_up;
    m_position += offset;
    m_target += offset;
}

void Camera::move_free_fly(const Vec3& local_delta) {
    m_transitioning = false;
    const Vec3 delta = right() * local_delta.x + m_world_up * local_delta.y + forward() * local_delta.z;
    m_position += delta;
    m_target += delta;
}

void Camera::rotate_free_fly(f32 delta_yaw, f32 delta_pitch) {
    m_transitioning = false;
    m_yaw += delta_yaw;
    m_pitch = std::clamp(m_pitch + delta_pitch, -kMaxPitch, kMaxPitch);
    const Vec3 dir{
        std::cos(m_pitch) * std::sin(m_yaw),
        -std::sin(m_pitch),
        -std::cos(m_pitch) * std::cos(m_yaw)
    };
    m_target = m_position + glm::normalize(dir) * m_distance;
}

void Camera::set_presets(std::vector<CameraPreset> presets) {
    m_presets = std::move(presets);
}

void Camera::apply_preset(usize index, bool smooth, f32 duration) {
    if (index >= m_presets.size()) {
        return;
    }
    const auto& preset = m_presets[index];
    m_dof = preset.dof;
    if (smooth) {
        transition_to(preset.position, preset.target, preset.fov_deg, duration);
    } else {
        set_position_target(preset.position, preset.target);
        set_fov(preset.fov_deg);
    }
}

void Camera::transition_to(const Vec3& position, const Vec3& target, f32 fov_deg, f32 duration) {
    m_transitioning = true;
    m_transition_time = 0.0f;
    m_transition_duration = std::max(duration, 0.01f);
    m_trans_start_pos = m_position;
    m_trans_start_target = m_target;
    m_trans_start_fov = m_fov_deg;
    m_trans_end_pos = position;
    m_trans_end_target = target;
    m_trans_end_fov = std::clamp(fov_deg, 15.0f, 110.0f);
}

void Camera::add_impact_shake(f32 intensity, f32 duration) {
    m_shake_intensity = std::clamp(intensity, 0.0f, 0.5f);
    m_shake_duration = std::max(duration, 0.01f);
    m_shake_time = 0.0f;
}

Vec3 Camera::forward() const noexcept {
    const Vec3 d = m_target - m_position;
    const f32 len = glm::length(d);
    return len > 1e-5f ? d / len : Vec3{0.0f, 0.0f, -1.0f};
}

Vec3 Camera::right() const noexcept {
    const Vec3 r = glm::cross(forward(), m_world_up);
    const f32 len = glm::length(r);
    return len > 1e-5f ? r / len : Vec3{1.0f, 0.0f, 0.0f};
}

Vec3 Camera::up() const noexcept {
    return glm::normalize(glm::cross(right(), forward()));
}

void Camera::set_view_preset(CameraViewPreset preset, const Vec3& target, f32 distance) {
    switch (preset) {
        case CameraViewPreset::Front:
            set_orbit(target, distance, 0.0f, 0.0f);
            break;
        case CameraViewPreset::Side:
            set_orbit(target, distance, 1.5707963f, 0.0f);
            break;
        case CameraViewPreset::Top:
            set_orbit(target, distance, 0.0f, kMaxPitch);
            break;
        case CameraViewPreset::Isometric:
            set_orbit(target, distance, 0.7853982f, 0.6154797f);
            break;
    }
}

void Camera::fit_to_bounds(const glm::vec3& min_b, const glm::vec3& max_b) {
    const Vec3 center = (min_b + max_b) * 0.5f;
    const Vec3 extent = max_b - min_b;
    const f32 radius = std::max(glm::length(extent) * 0.5f, 0.25f);
    const f32 half_fov = glm::radians(m_fov_deg) * 0.5f;
    const f32 distance = radius / std::max(std::sin(half_fov), 0.1f);

    m_target = center;
    m_ortho_size = radius * 1.15f;
    m_distance = std::clamp(distance, kMinDistance, kMaxDistance);
    m_transitioning = false;
    sync_position_from_orbit();
}

Mat4 Camera::view_matrix() const {
    return glm::lookAt(position(), m_target, m_world_up);
}

Mat4 Camera::projection_matrix() const {
    return projection_matrix(m_aspect);
}

Mat4 Camera::projection_matrix(f32 aspect) const {
    const f32 safe_aspect = aspect > 0.0f ? aspect : (16.0f / 9.0f);
    Mat4 proj{1.0f};
    if (m_projection_mode == ProjectionMode::Orthographic) {
        const f32 half_h = m_ortho_size;
        const f32 half_w = half_h * safe_aspect;
        proj = glm::ortho(-half_w, half_w, -half_h, half_h, m_near, m_far);
    } else {
        proj = glm::perspective(glm::radians(m_fov_deg), safe_aspect, m_near, m_far);
    }
    proj[1][1] *= -1.0f; // Vulkan clip-space Y flip
    return proj;
}

Mat4 Camera::view_projection_matrix() const {
    return projection_matrix() * view_matrix();
}

void Camera::sync_orbit_from_position() {
    const Vec3 offset = m_position - m_target;
    m_distance = std::clamp(glm::length(offset), kMinDistance, kMaxDistance);
    const Vec3 n = m_distance > 1e-5f ? offset / m_distance : Vec3{0.0f, 0.0f, 1.0f};
    m_pitch = std::clamp(std::asin(std::clamp(n.y, -1.0f, 1.0f)), -kMaxPitch, kMaxPitch);
    m_yaw = std::atan2(n.x, n.z);
}

void Camera::sync_position_from_orbit() {
    const Vec3 offset{
        m_distance * std::cos(m_pitch) * std::sin(m_yaw),
        m_distance * std::sin(m_pitch),
        m_distance * std::cos(m_pitch) * std::cos(m_yaw)
    };
    m_position = m_target + offset;
}

} // namespace aqua
