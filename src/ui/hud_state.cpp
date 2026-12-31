#include "ui/hud_state.hpp"

#include <algorithm>

namespace aqua::ui {

bool PhysicsParametersSI::validate_and_clamp() {
    bool changed = false;
    auto clamp_field = [&](f32& v, f32 lo, f32 hi) {
        const f32 c = std::clamp(v, lo, hi);
        if (c != v) {
            v = c;
            changed = true;
        }
    };

    clamp_field(density_kg_m3, 100.0f, 5000.0f);
    clamp_field(dynamic_viscosity_pa_s, 1e-5f, 10.0f);
    clamp_field(surface_tension_n_m, 0.0f, 1.0f);
    clamp_field(gravity_m_s2, 0.0f, 50.0f);
    clamp_field(smoothing_length_m, 0.005f, 0.5f);
    clamp_field(time_step_s, 1e-5f, 0.05f);
    clamp_field(pressure_residual_tol, 1e-6f, 0.1f);
    max_solver_iterations = std::clamp(max_solver_iterations, 1u, 128u);
    return changed;
}

void HudState::sync_gallery(const SceneManager& scene_manager) {
    m_experiment_cards.clear();
    const auto& scenes = scene_manager.scenes();
    m_experiment_cards.reserve(scenes.size());

    const usize current = scene_manager.current_index();
    for (usize i = 0; i < scenes.size(); ++i) {
        const auto& s = scenes[i];
        m_experiment_cards.push_back(ExperimentCardState{
            .id = s.id,
            .code = s.code,
            .name = s.name,
            .objective = s.scientific_objective,
            .selected = (i == current)
        });
    }
}

} // namespace aqua::ui
