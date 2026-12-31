#pragma once

#include "camera/camera.hpp"
#include "core/config.hpp"
#include "core/types.hpp"
#include <string>
#include <vector>

namespace aqua {

struct EmitterConfig {
    std::string name;
    Vec3 position{0.0f, 1.0f, 0.0f};
    Vec3 direction{0.0f, -1.0f, 0.0f};
    f32 speed{2.0f};
    f32 radius{0.15f};
    f32 rate_per_second{2000.0f};
    bool active{true};
};

struct ObstacleConfig {
    std::string name;
    Vec3 position{0.0f};
    Vec3 scale{1.0f};
    Vec3 color{0.35f, 0.40f, 0.46f};
    bool is_glass{false};
};

struct RigidBodyConfig {
    std::string name;
    Vec3 position{0.0f, 1.0f, 0.0f};
    f32 radius{0.18f};
    f32 density{600.0f}; // kg/m^3
};

struct MeasurementProbeConfig {
    std::string name;
    Vec3 position{0.0f};
    std::string quantity; // "pressure", "velocity", "density", "elevation"
};

struct BoundaryConditionConfig {
    std::string boundary_name;
    std::string type; // "NoSlip", "FreeSlip", "Inlet", "Outlet", "Solid", "Moving"
    Vec3 velocity{0.0f};
};

struct LightingConfig {
    Vec3 key_light_dir{-0.45f, -0.80f, -0.35f};
    Vec3 key_light_color{0.96f, 0.97f, 1.00f};
    f32 key_light_intensity{2.4f};
    Vec3 ambient_color{0.16f, 0.18f, 0.21f};
    Vec3 sky_zenith_color{0.11f, 0.12f, 0.14f};
    Vec3 sky_horizon_color{0.18f, 0.20f, 0.23f};
    f32 fog_density{0.0f};
    f32 exposure{1.0f};
};

struct SceneDefinition {
    u32 id{0};
    std::string code; // "01" .. "08"
    std::string name;
    std::string scientific_objective;
    std::string initial_conditions;
    std::string description;
    SimConfig sim{};
    LightingConfig lighting{};
    std::vector<BoundaryConditionConfig> boundary_conditions;
    std::vector<MeasurementProbeConfig> probes;
    std::vector<EmitterConfig> emitters;
    std::vector<ObstacleConfig> obstacles;
    std::vector<RigidBodyConfig> rigid_bodies;
    std::vector<CameraPreset> camera_presets;
};

class SceneManager {
public:
    SceneManager();

    [[nodiscard]] usize scene_count() const noexcept { return m_scenes.size(); }
    [[nodiscard]] const std::vector<SceneDefinition>& scenes() const noexcept { return m_scenes; }
    [[nodiscard]] const SceneDefinition& current_scene() const;
    [[nodiscard]] usize current_index() const noexcept { return m_current_index; }

    bool select_scene(usize index);
    bool select_scene_by_id(u32 id);
    void next_scene();
    void prev_scene();

private:
    void init_scenes();

    std::vector<SceneDefinition> m_scenes;
    usize m_current_index{0};
};

} // namespace aqua
