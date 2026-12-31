#pragma once

#include "core/types.hpp"
#include "input/input_manager.hpp"
#include "scenes/scene_manager.hpp"
#include "ui/ui_theme.hpp"
#include <string>
#include <vector>

namespace aqua::ui {

enum class ScreenState {
    MainMenu,
    SceneGallery,
    SimulationHUD
};

struct HudMetrics {
    f32 fps{0.0f};
    f32 gpu_frame_ms{0.0f};
    f32 sim_frame_ms{0.0f};
    u32 particle_count{0};
    f32 sim_time_seconds{0.0f};
    u32 active_emitters{0};
    u32 solver_iterations{0};
};

struct SceneCardState {
    u32 id{0};
    std::string code;
    std::string name;
    std::string subtitle;
    std::string thumbnail_key;
    bool selected{false};
};

struct ControlPanelState {
    bool expanded{true};
    bool paused{false};
    bool slow_motion{false};
    f32 time_scale{1.0f};
    InteractionMode interaction_mode{InteractionMode::OrbitCamera};
    f32 viscosity{0.02f};
    f32 surface_tension{0.05f};
    f32 gravity_scale{1.0f};
};

class HudState {
public:
    HudState() = default;

    void sync_gallery(const SceneManager& scene_manager);
    void update_metrics(const HudMetrics& metrics) noexcept { m_metrics = metrics; }

    void set_screen(ScreenState screen) noexcept { m_screen = screen; }
    [[nodiscard]] ScreenState screen() const noexcept { return m_screen; }

    void toggle_control_panel() noexcept { m_controls.expanded = !m_controls.expanded; }
    void toggle_hud_visibility() noexcept { m_hud_visible = !m_hud_visible; }
    [[nodiscard]] bool hud_visible() const noexcept { return m_hud_visible; }

    [[nodiscard]] const UITheme& theme() const noexcept { return m_theme; }
    [[nodiscard]] const HudMetrics& metrics() const noexcept { return m_metrics; }
    [[nodiscard]] const std::vector<SceneCardState>& gallery_cards() const noexcept { return m_gallery_cards; }
    [[nodiscard]] ControlPanelState& controls() noexcept { return m_controls; }
    [[nodiscard]] const ControlPanelState& controls() const noexcept { return m_controls; }

private:
    ScreenState m_screen{ScreenState::MainMenu};
    bool m_hud_visible{true};
    UITheme m_theme{};
    HudMetrics m_metrics{};
    ControlPanelState m_controls{};
    std::vector<SceneCardState> m_gallery_cards;
};

} // namespace aqua::ui
