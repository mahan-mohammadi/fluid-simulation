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
    Vec3 color{0.2f, 0.25f, 0.3f};
    bool is_glass{false};
};

struct RigidBodyConfig {
    std::string name;
    Vec3 position{0.0f, 1.0f, 0.0f};
    f32 radius{0.18f};
    f32 density{600.0f}; // < 1000 floats in water
};

struct LightingConfig {
    Vec3 key_light_dir{-0.4f, -0.8f, -0.3f};
    Vec3 key_light_color{1.0f, 0.98f, 0.94f};
    f32 key_light_intensity{3.0f};
    Vec3 ambient_color{0.04f, 0.08f, 0.14f};
    Vec3 sky_zenith_color{0.02f, 0.05f, 0.12f};
    Vec3 sky_horizon_color{0.08f, 0.20f, 0.32f};
    f32 fog_density{0.015f};
    f32 exposure{1.15f};
};

struct SceneDefinition {
    u32 id{0};
    std::string code;         // "01" .. "07"
    std::string name;
    std::string subtitle;
    std::string description;
    std::string thumbnail_key;
    SimConfig sim{};
    LightingConfig lighting{};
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
