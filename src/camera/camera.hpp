#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>

namespace aqua {

enum class CameraMode {
    Orbit,
    FreeFly,
    Cinematic
};

enum class ProjectionMode {
    Perspective,
    Orthographic
};

enum class CameraViewPreset {
    Front,
    Side,
    Top,
    Isometric
};

struct DepthOfFieldSettings {
    bool enabled{false};
    f32 focus_distance{4.0f};
    f32 aperture{2.8f};
    f32 max_blur_radius{4.0f};
};

struct CameraPreset {
    std::string name;
    Vec3 position{0.0f, 2.0f, 5.0f};
    Vec3 target{0.0f, 0.8f, 0.0f};
    f32 fov_deg{45.0f};
    DepthOfFieldSettings dof{};
};

class Camera {
public:
    Camera();

    void update(f32 dt);

    void set_mode(CameraMode mode) noexcept { m_mode = mode; }
    [[nodiscard]] CameraMode mode() const noexcept { return m_mode; }

    void set_projection_mode(ProjectionMode mode) noexcept { m_projection_mode = mode; }
    [[nodiscard]] ProjectionMode projection_mode() const noexcept { return m_projection_mode; }

    void set_ortho_size(f32 size) noexcept { m_ortho_size = size > 0.05f ? size : 0.05f; }
    [[nodiscard]] f32 ortho_size() const noexcept { return m_ortho_size; }

    void set_view_preset(CameraViewPreset preset, const Vec3& target, f32 distance);
    void fit_to_bounds(const glm::vec3& min_b, const glm::vec3& max_b);

    void set_aspect(f32 aspect) noexcept { m_aspect = aspect > 0.0f ? aspect : 16.0f / 9.0f; }
    void set_clip_planes(f32 near_plane, f32 far_plane) noexcept;
    void set_fov(f32 fov_deg) noexcept;

    void set_position_target(const Vec3& position, const Vec3& target);
    void set_orbit(const Vec3& target, f32 distance, f32 yaw_rad, f32 pitch_rad);

    void orbit(f32 delta_yaw, f32 delta_pitch);
    void zoom(f32 delta_distance);
    void pan(f32 delta_right, f32 delta_up);
    void move_free_fly(const Vec3& local_delta);
    void rotate_free_fly(f32 delta_yaw, f32 delta_pitch);

    void set_presets(std::vector<CameraPreset> presets);
    void apply_preset(usize index, bool smooth = true, f32 duration = 0.8f);
    void transition_to(const Vec3& position, const Vec3& target, f32 fov_deg, f32 duration = 0.8f);
    [[nodiscard]] const std::vector<CameraPreset>& presets() const noexcept { return m_presets; }

    void add_impact_shake(f32 intensity, f32 duration = 0.25f);
    void set_dof(const DepthOfFieldSettings& dof) noexcept { m_dof = dof; }
    [[nodiscard]] const DepthOfFieldSettings& dof() const noexcept { return m_dof; }

    [[nodiscard]] Vec3 position() const noexcept { return m_position + m_shake_offset; }
    [[nodiscard]] Vec3 target() const noexcept { return m_target; }
    [[nodiscard]] Vec3 forward() const noexcept;
    [[nodiscard]] Vec3 right() const noexcept;
    [[nodiscard]] Vec3 up() const noexcept;
    [[nodiscard]] f32 fov_deg() const noexcept { return m_fov_deg; }
    [[nodiscard]] f32 distance() const noexcept { return m_distance; }
    [[nodiscard]] f32 yaw() const noexcept { return m_yaw; }
    [[nodiscard]] f32 pitch() const noexcept { return m_pitch; }

    [[nodiscard]] Mat4 view_matrix() const;
    [[nodiscard]] Mat4 projection_matrix() const;
    [[nodiscard]] Mat4 projection_matrix(f32 aspect) const;
    [[nodiscard]] Mat4 view_projection_matrix() const;

private:
    void sync_orbit_from_position();
    void sync_position_from_orbit();

    CameraMode m_mode{CameraMode::Orbit};
    ProjectionMode m_projection_mode{ProjectionMode::Perspective};
    f32 m_ortho_size{2.5f};

    Vec3 m_position{0.0f, 2.2f, 4.8f};
    Vec3 m_target{0.0f, 0.7f, 0.0f};
    Vec3 m_world_up{0.0f, 1.0f, 0.0f};

    f32 m_distance{5.0f};
    f32 m_yaw{0.0f};
    f32 m_pitch{0.3f};

    f32 m_fov_deg{45.0f};
    f32 m_aspect{16.0f / 9.0f};
    f32 m_near{0.05f};
    f32 m_far{250.0f};

    // Smooth transition state
    bool m_transitioning{false};
    f32 m_transition_time{0.0f};
    f32 m_transition_duration{0.8f};
    Vec3 m_trans_start_pos{0.0f};
    Vec3 m_trans_start_target{0.0f};
    f32 m_trans_start_fov{45.0f};
    Vec3 m_trans_end_pos{0.0f};
    Vec3 m_trans_end_target{0.0f};
    f32 m_trans_end_fov{45.0f};

    // Subtle impact shake state
    f32 m_shake_time{0.0f};
    f32 m_shake_duration{0.0f};
    f32 m_shake_intensity{0.0f};
    Vec3 m_shake_offset{0.0f};

    // Cinematic orbit speed
    f32 m_cinematic_yaw_speed{0.18f};

    DepthOfFieldSettings m_dof{};
    std::vector<CameraPreset> m_presets;
};

} // namespace aqua
