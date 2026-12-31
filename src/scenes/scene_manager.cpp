#include "scenes/scene_manager.hpp"

namespace aqua {

SceneManager::SceneManager() {
    init_scenes();
}

const SceneDefinition& SceneManager::current_scene() const {
    return m_scenes.at(m_current_index);
}

bool SceneManager::select_scene(usize index) {
    if (index >= m_scenes.size()) {
        return false;
    }
    m_current_index = index;
    return true;
}

bool SceneManager::select_scene_by_id(u32 id) {
    for (usize i = 0; i < m_scenes.size(); ++i) {
        if (m_scenes[i].id == id) {
            m_current_index = i;
            return true;
        }
    }
    return false;
}

void SceneManager::next_scene() {
    if (!m_scenes.empty()) {
        m_current_index = (m_current_index + 1) % m_scenes.size();
    }
}

void SceneManager::prev_scene() {
    if (!m_scenes.empty()) {
        m_current_index = (m_current_index + m_scenes.size() - 1) % m_scenes.size();
    }
}

void SceneManager::init_scenes() {
    m_scenes.clear();
    m_scenes.reserve(7);

    // 01 The Ocean Lab
    {
        SceneDefinition s{};
        s.id = 1;
        s.code = "01";
        s.name = "The Ocean Lab";
        s.subtitle = "Precision wave tank and caustic basin";
        s.description = "A deep-navy research tank tuned for crisp surface waves, volumetric caustics, and interactive buoyancy probes.";
        s.thumbnail_key = "scene_01_ocean_lab";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 65536;
        s.sim.bounds = AABB{Vec3{-2.5f, 0.0f, -1.5f}, Vec3{2.5f, 2.2f, 1.5f}};
        s.lighting.sky_zenith_color = Vec3{0.01f, 0.04f, 0.10f};
        s.lighting.sky_horizon_color = Vec3{0.04f, 0.18f, 0.30f};
        s.emitters.push_back({"West Wave Jet", Vec3{-2.2f, 0.6f, 0.0f}, Vec3{1.0f, -0.1f, 0.0f}, 3.2f, 0.25f, 4500.0f, true});
        s.rigid_bodies.push_back({"Buoyancy Probe A", Vec3{0.2f, 1.1f, 0.0f}, 0.22f, 450.0f});
        s.camera_presets = {
            {"Hero Tank", Vec3{0.0f, 2.3f, 5.4f}, Vec3{0.0f, 0.7f, 0.0f}, 45.0f, {true, 5.6f, 4.0f, 2.5f}},
            {"Surface Skim", Vec3{-3.0f, 0.9f, 2.8f}, Vec3{0.4f, 0.5f, 0.0f}, 38.0f, {true, 3.8f, 2.8f, 3.5f}},
        };
        m_scenes.push_back(std::move(s));
    }

    // 02 The Waterfall
    {
        SceneDefinition s{};
        s.id = 2;
        s.code = "02";
        s.name = "The Waterfall";
        s.subtitle = "High-velocity cascade over terraced basalt";
        s.description = "A vertical spill emitter driving turbulent mist, aerated foam trails, and plunging splash energy.";
        s.thumbnail_key = "scene_02_waterfall";
        s.sim.solver = SolverType::PBF;
        s.sim.max_particles = 98304;
        s.sim.bounds = AABB{Vec3{-2.0f, 0.0f, -2.0f}, Vec3{2.0f, 4.2f, 2.0f}};
        s.lighting.key_light_dir = Vec3{-0.5f, -0.65f, -0.55f};
        s.emitters.push_back({"Upper Crest", Vec3{-0.8f, 3.8f, 0.0f}, Vec3{0.6f, -0.8f, 0.0f}, 4.5f, 0.35f, 9000.0f, true});
        s.obstacles.push_back({"Basalt Ledge", Vec3{-0.9f, 2.6f, 0.0f}, Vec3{1.2f, 0.35f, 2.2f}, Vec3{0.11f, 0.13f, 0.16f}, false});
        s.camera_presets = {
            {"Cascade Overview", Vec3{3.6f, 2.6f, 4.4f}, Vec3{0.0f, 1.8f, 0.0f}, 48.0f, {}},
            {"Plunge Pool", Vec3{1.8f, 0.7f, 2.6f}, Vec3{0.2f, 0.8f, 0.0f}, 40.0f, {true, 3.0f, 2.4f, 3.0f}},
        };
        m_scenes.push_back(std::move(s));
    }

    // 03 The Glass Lab
    {
        SceneDefinition s{};
        s.id = 3;
        s.code = "03";
        s.name = "The Glass Lab";
        s.subtitle = "Refractive vessels and precision pouring";
        s.description = "Clear borosilicate prisms and suspended glass baffles designed to highlight refraction and dispersion.";
        s.thumbnail_key = "scene_03_glass_lab";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 49152;
        s.sim.bounds = AABB{Vec3{-1.6f, 0.0f, -1.6f}, Vec3{1.6f, 2.6f, 1.6f}};
        s.lighting.exposure = 1.25f;
        s.emitters.push_back({"Nozzle Stream", Vec3{0.0f, 2.3f, 0.0f}, Vec3{0.0f, -1.0f, 0.0f}, 2.4f, 0.12f, 3500.0f, true});
        s.obstacles.push_back({"Glass Prism", Vec3{0.0f, 1.0f, 0.0f}, Vec3{0.65f, 0.65f, 0.65f}, Vec3{0.65f, 0.90f, 1.0f}, true});
        s.camera_presets = {
            {"Studio Macro", Vec3{2.4f, 1.6f, 3.0f}, Vec3{0.0f, 1.0f, 0.0f}, 36.0f, {true, 3.9f, 2.0f, 4.0f}},
        };
        m_scenes.push_back(std::move(s));
    }

    // 04 The Dam Break
    {
        SceneDefinition s{};
        s.id = 4;
        s.code = "04";
        s.name = "The Dam Break";
        s.subtitle = "Classic benchmark column collapse";
        s.description = "An elevated water column released against central pillars to showcase shockwaves and secondary splashes.";
        s.thumbnail_key = "scene_04_dam_break";
        s.sim.solver = SolverType::FLIP;
        s.sim.max_particles = 131072;
        s.sim.bounds = AABB{Vec3{-3.0f, 0.0f, -1.5f}, Vec3{3.0f, 2.6f, 1.5f}};
        s.obstacles.push_back({"Center Pillar", Vec3{0.6f, 0.7f, 0.0f}, Vec3{0.35f, 1.4f, 0.35f}, Vec3{0.20f, 0.24f, 0.28f}, false});
        s.rigid_bodies.push_back({"Float Crate", Vec3{-0.5f, 0.8f, 0.2f}, 0.20f, 520.0f});
        s.camera_presets = {
            {"Side Elevation", Vec3{0.0f, 2.0f, 6.2f}, Vec3{0.0f, 0.8f, 0.0f}, 45.0f, {}},
            {"Impact Angle", Vec3{3.2f, 1.4f, 3.4f}, Vec3{0.5f, 0.6f, 0.0f}, 42.0f, {}},
        };
        m_scenes.push_back(std::move(s));
    }

    // 05 The Infinite Studio
    {
        SceneDefinition s{};
        s.id = 5;
        s.code = "05";
        s.name = "The Infinite Studio";
        s.subtitle = "Minimal cyclorama for clean fluid studies";
        s.description = "A seamless dark-to-cyan studio sweep with soft overhead lighting and zero visual clutter.";
        s.thumbnail_key = "scene_05_infinite_studio";
        s.sim.solver = SolverType::SPH;
        s.sim.max_particles = 65536;
        s.sim.bounds = AABB{Vec3{-2.2f, 0.0f, -2.2f}, Vec3{2.2f, 2.4f, 2.2f}};
        s.lighting.fog_density = 0.008f;
        s.emitters.push_back({"Center Fountain", Vec3{0.0f, 0.3f, 0.0f}, Vec3{0.0f, 1.0f, 0.0f}, 4.8f, 0.16f, 5000.0f, true});
        s.camera_presets = {
            {"Clean 3/4", Vec3{3.4f, 2.1f, 3.8f}, Vec3{0.0f, 0.8f, 0.0f}, 40.0f, {}},
        };
        m_scenes.push_back(std::move(s));
    }

    // 06 The Wave Chamber
    {
        SceneDefinition s{};
        s.id = 6;
        s.code = "06";
        s.name = "The Wave Chamber";
        s.subtitle = "Dual opposing jets and harmonic crests";
        s.description = "A narrow acoustic channel with opposing wave generators creating standing interference patterns.";
        s.thumbnail_key = "scene_06_wave_chamber";
        s.sim.solver = SolverType::PBF;
        s.sim.max_particles = 81920;
        s.sim.bounds = AABB{Vec3{-3.5f, 0.0f, -1.0f}, Vec3{3.5f, 2.0f, 1.0f}};
        s.emitters.push_back({"Left Piston", Vec3{-3.2f, 0.55f, 0.0f}, Vec3{1.0f, 0.15f, 0.0f}, 3.6f, 0.25f, 3500.0f, true});
        s.emitters.push_back({"Right Piston", Vec3{3.2f, 0.55f, 0.0f}, Vec3{-1.0f, 0.15f, 0.0f}, 3.6f, 0.25f, 3500.0f, true});
        s.camera_presets = {
            {"Chamber Wide", Vec3{0.0f, 1.8f, 5.8f}, Vec3{0.0f, 0.65f, 0.0f}, 44.0f, {}},
        };
        m_scenes.push_back(std::move(s));
    }

    // 07 The Cosmic Water Gallery
    {
        SceneDefinition s{};
        s.id = 7;
        s.code = "07";
        s.name = "The Cosmic Water Gallery";
        s.subtitle = "Low-gravity sculptural ribbons and electric glow";
        s.description = "Micro-gravity fluid ribbons illuminated by cyan rim light against a deep obsidian gallery void.";
        s.thumbnail_key = "scene_07_cosmic_gallery";
        s.sim.solver = SolverType::MLS_MPM;
        s.sim.max_particles = 98304;
        s.sim.gravity = Vec3{0.0f, -1.2f, 0.0f};
        s.sim.surface_tension = 0.18f;
        s.sim.bounds = AABB{Vec3{-2.4f, 0.0f, -2.4f}, Vec3{2.4f, 3.2f, 2.4f}};
        s.lighting.ambient_color = Vec3{0.01f, 0.04f, 0.09f};
        s.lighting.sky_zenith_color = Vec3{0.005f, 0.01f, 0.03f};
        s.lighting.sky_horizon_color = Vec3{0.02f, 0.10f, 0.22f};
        s.emitters.push_back({"Orbital Arc A", Vec3{-1.4f, 1.8f, 0.0f}, Vec3{0.8f, 0.2f, 0.6f}, 2.2f, 0.14f, 3000.0f, true});
        s.emitters.push_back({"Orbital Arc B", Vec3{1.4f, 1.4f, 0.0f}, Vec3{-0.8f, 0.3f, -0.6f}, 2.2f, 0.14f, 3000.0f, true});
        s.camera_presets = {
            {"Gallery Drift", Vec3{0.0f, 2.2f, 5.2f}, Vec3{0.0f, 1.4f, 0.0f}, 46.0f, {true, 5.2f, 2.2f, 3.0f}},
        };
        m_scenes.push_back(std::move(s));
    }
}

} // namespace aqua
