#pragma once

#include "core/types.hpp"

#include <string_view>

namespace aqua::rendering {

enum class LightingPreset : u32 {
    Laboratory = 0,
    NeutralScientific = 1,
    OutdoorDaylight = 2,
    Studio = 3,
    DramaticLowKey = 4
};

struct LightingConfig {
    LightingPreset preset{LightingPreset::Laboratory};
    Vec3 key_light_dir{0.42f, 0.78f, 0.46f};
    Vec3 key_light_color{0.98f, 0.99f, 1.0f};
    f32 key_light_intensity{2.4f};
    Vec3 sky_color{0.62f, 0.70f, 0.80f};
    Vec3 ground_color{0.18f, 0.20f, 0.23f};
    f32 ambient_strength{0.35f};
    f32 shadow_strength{0.65f};
    f32 exposure{1.0f};
};

inline std::string_view lighting_preset_name(LightingPreset preset) noexcept {
    switch (preset) {
        case LightingPreset::Laboratory:        return "Laboratory";
        case LightingPreset::NeutralScientific: return "Neutral Scientific";
        case LightingPreset::OutdoorDaylight:   return "Outdoor Daylight";
        case LightingPreset::Studio:            return "Studio";
        case LightingPreset::DramaticLowKey:    return "Dramatic Low-Key";
    }
    return "Laboratory";
}

inline LightingConfig make_lighting_config(LightingPreset preset) noexcept {
    LightingConfig cfg{};
    cfg.preset = preset;
    switch (preset) {
        case LightingPreset::Laboratory:
            cfg.key_light_dir = glm::normalize(Vec3(0.42f, 0.78f, 0.46f));
            cfg.key_light_color = Vec3(0.98f, 0.99f, 1.0f);
            cfg.key_light_intensity = 2.4f;
            cfg.sky_color = Vec3(0.62f, 0.70f, 0.80f);
            cfg.ground_color = Vec3(0.18f, 0.20f, 0.23f);
            cfg.ambient_strength = 0.35f;
            cfg.shadow_strength = 0.65f;
            cfg.exposure = 1.0f;
            break;

        case LightingPreset::NeutralScientific:
            cfg.key_light_dir = glm::normalize(Vec3(0.35f, 0.85f, 0.38f));
            cfg.key_light_color = Vec3(1.0f, 1.0f, 1.0f);
            cfg.key_light_intensity = 2.0f;
            cfg.sky_color = Vec3(0.72f, 0.74f, 0.76f);
            cfg.ground_color = Vec3(0.28f, 0.29f, 0.31f);
            cfg.ambient_strength = 0.48f;
            cfg.shadow_strength = 0.40f;
            cfg.exposure = 1.0f;
            break;

        case LightingPreset::OutdoorDaylight:
            cfg.key_light_dir = glm::normalize(Vec3(0.55f, 0.68f, 0.48f));
            cfg.key_light_color = Vec3(1.0f, 0.95f, 0.86f);
            cfg.key_light_intensity = 3.2f;
            cfg.sky_color = Vec3(0.50f, 0.72f, 0.95f);
            cfg.ground_color = Vec3(0.24f, 0.22f, 0.19f);
            cfg.ambient_strength = 0.30f;
            cfg.shadow_strength = 0.78f;
            cfg.exposure = 0.95f;
            break;

        case LightingPreset::Studio:
            cfg.key_light_dir = glm::normalize(Vec3(-0.38f, 0.72f, 0.58f));
            cfg.key_light_color = Vec3(0.99f, 0.98f, 0.96f);
            cfg.key_light_intensity = 2.6f;
            cfg.sky_color = Vec3(0.55f, 0.57f, 0.60f);
            cfg.ground_color = Vec3(0.14f, 0.15f, 0.17f);
            cfg.ambient_strength = 0.38f;
            cfg.shadow_strength = 0.58f;
            cfg.exposure = 1.05f;
            break;

        case LightingPreset::DramaticLowKey:
            cfg.key_light_dir = glm::normalize(Vec3(0.68f, 0.42f, -0.60f));
            cfg.key_light_color = Vec3(0.92f, 0.95f, 1.0f);
            cfg.key_light_intensity = 2.8f;
            cfg.sky_color = Vec3(0.18f, 0.22f, 0.28f);
            cfg.ground_color = Vec3(0.05f, 0.06f, 0.07f);
            cfg.ambient_strength = 0.14f;
            cfg.shadow_strength = 0.88f;
            cfg.exposure = 1.1f;
            break;
    }
    return cfg;
}

} // namespace aqua::rendering
