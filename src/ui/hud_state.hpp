#pragma once

#include "camera/camera.hpp"
#include "core/types.hpp"
#include "input/input_manager.hpp"
#include "scenes/scene_manager.hpp"
#include "ui/ui_theme.hpp"
#include <string>
#include <vector>

namespace aqua::ui {

enum class ScreenState {
    ExperimentBrowser,
    Workstation
};

enum class VisualizationMode {
    FluidSurface,
    Particles,
    VelocityMagnitude,
    VelocityVectors,
    Pressure,
    Density,
    Vorticity,
    KineticEnergy,
    Temperature,
    SurfaceNormals,
    FluidBoundaries,
    CollisionGeometry
};

enum class ColormapType {
    Viridis,
    Inferno,
    Plasma,
    Coolwarm
};

enum class BoundaryConditionType {
    NoSlip,
    FreeSlip,
    Inlet,
    Outlet,
    Solid,
    Moving
};

enum class ClipAxis {
    X,
    Y,
    Z
};

enum class LightingPreset {
    Laboratory,
    NeutralScientific,
    OutdoorDaylight,
    Studio,
    DramaticLowKey
};

struct ViewportToolbarState {
    VisualizationMode render_mode{VisualizationMode::FluidSurface};
    LightingPreset lighting_preset{LightingPreset::Laboratory};
    ProjectionMode projection_mode{ProjectionMode::Perspective};
    bool show_grid{true};
    bool show_axes{true};
    bool show_rulers{true};
    bool show_surface{true};
    bool show_particles{false};
    bool orientation_gizmo_enabled{true};
    f32 scale_bar_meters{1.0f};
};

struct ColorLegendState {
    ColormapType colormap{ColormapType::Viridis};
    f32 min_value{0.0f};
    f32 max_value{5.0f};
    std::string units{"m/s"};
    bool auto_range{true};
};

struct ClippingPlaneState {
    bool enabled{false};
    ClipAxis axis{ClipAxis::Z};
    f32 offset{0.0f}; // normalized [-1, 1] or world-space meters
};

struct PhysicsParametersSI {
    f32 density_kg_m3{998.2f};         // kg/m^3
    f32 dynamic_viscosity_pa_s{0.001f};// Pa*s
    f32 surface_tension_n_m{0.0728f};  // N/m
    f32 gravity_m_s2{9.80665f};        // m/s^2
    f32 smoothing_length_m{0.045f};    // m
    f32 time_step_s{1.0f / 120.0f};    // s
    u32 max_solver_iterations{12};
    f32 pressure_residual_tol{1e-3f};

    bool validate_and_clamp();
};

struct BoundaryAssignment {
    std::string surface_name;
    BoundaryConditionType type{BoundaryConditionType::NoSlip};
    Vec3 prescribed_velocity{0.0f}; // m/s (for Inlet / Moving)
};

struct SimulationControlState {
    bool paused{false};
    bool single_step_requested{false};
    bool reset_requested{false};
    bool checkpoint_save_requested{false};
    bool checkpoint_load_requested{false};
    bool csv_export_requested{false};
    std::string checkpoint_path{"checkpoint.aqua"};
    std::string csv_export_path{"metrics_export.csv"};
    f32 time_scale{1.0f};
    InteractionMode interaction_mode{InteractionMode::OrbitCamera};
};

struct ValidationMetrics {
    f32 fps{0.0f};
    f32 cpu_frame_ms{0.0f};
    f32 gpu_frame_ms{0.0f};
    u32 particle_count{0};
    u32 avg_neighbor_count{0};
    u32 solver_iterations{0};
    f32 sim_time_seconds{0.0f};
    f32 mass_error_percent{0.0f};
    f32 momentum_error_percent{0.0f};
    f32 pressure_residual{0.0f};
};

struct ExperimentCardState {
    u32 id{0};
    std::string code;
    std::string name;
    std::string objective;
    bool selected{false};
};

class HudState {
public:
    HudState() = default;

    void sync_gallery(const SceneManager& scene_manager);
    void update_metrics(const ValidationMetrics& metrics) noexcept { m_metrics = metrics; }

    void set_screen(ScreenState screen) noexcept { m_screen = screen; }
    [[nodiscard]] ScreenState screen() const noexcept { return m_screen; }

    void set_visualization_mode(VisualizationMode mode) noexcept { m_vis_mode = mode; }
    [[nodiscard]] VisualizationMode visualization_mode() const noexcept { return m_vis_mode; }

    [[nodiscard]] ColorLegendState& legend() noexcept { return m_legend; }
    [[nodiscard]] const ColorLegendState& legend() const noexcept { return m_legend; }

    [[nodiscard]] ClippingPlaneState& clipping_plane() noexcept { return m_clip; }
    [[nodiscard]] const ClippingPlaneState& clipping_plane() const noexcept { return m_clip; }

    [[nodiscard]] PhysicsParametersSI& physics_params() noexcept { return m_physics; }
    [[nodiscard]] const PhysicsParametersSI& physics_params() const noexcept { return m_physics; }

    [[nodiscard]] std::vector<BoundaryAssignment>& boundaries() noexcept { return m_boundaries; }
    [[nodiscard]] const std::vector<BoundaryAssignment>& boundaries() const noexcept { return m_boundaries; }

    [[nodiscard]] SimulationControlState& controls() noexcept { return m_controls; }
    [[nodiscard]] const SimulationControlState& controls() const noexcept { return m_controls; }

    [[nodiscard]] const UITheme& theme() const noexcept { return m_theme; }
    [[nodiscard]] const ValidationMetrics& metrics() const noexcept { return m_metrics; }
    [[nodiscard]] const std::vector<ExperimentCardState>& experiment_cards() const noexcept { return m_experiment_cards; }

    [[nodiscard]] ViewportToolbarState& toolbar() noexcept { return m_toolbar; }
    [[nodiscard]] const ViewportToolbarState& toolbar() const noexcept { return m_toolbar; }

    void toggle_hud_visibility() noexcept { m_hud_visible = !m_hud_visible; }
    [[nodiscard]] bool hud_visible() const noexcept { return m_hud_visible; }

private:
    ScreenState m_screen{ScreenState::Workstation};
    bool m_hud_visible{true};
    VisualizationMode m_vis_mode{VisualizationMode::FluidSurface};
    UITheme m_theme{};
    ViewportToolbarState m_toolbar{};
    ColorLegendState m_legend{};
    ClippingPlaneState m_clip{};
    PhysicsParametersSI m_physics{};
    std::vector<BoundaryAssignment> m_boundaries;
    SimulationControlState m_controls{};
    ValidationMetrics m_metrics{};
    std::vector<ExperimentCardState> m_experiment_cards;
};

} // namespace aqua::ui
