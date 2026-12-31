#pragma once

#include "core/types.hpp"

namespace aqua::ui {

// Restrained dark-graphite CFD workstation palette (ANSYS Fluent / ParaView aesthetic)
struct ColorPalette {
    Vec4 base_graphite{0.102f, 0.114f, 0.129f, 1.00f};        // #1A1D21
    Vec4 panel_surface{0.133f, 0.149f, 0.169f, 0.98f};        // #22262B
    Vec4 panel_header{0.161f, 0.180f, 0.204f, 1.00f};         // #292E34
    Vec4 panel_border{0.176f, 0.200f, 0.231f, 1.00f};         // #2D333B
    Vec4 accent_blue{0.231f, 0.510f, 0.965f, 1.00f};          // #3B82F6 (technical blue)
    Vec4 accent_slate{0.580f, 0.639f, 0.722f, 1.00f};         // #94A3B8 (muted slate)
    Vec4 text_primary{0.898f, 0.918f, 0.941f, 1.00f};         // #E5EAF0
    Vec4 text_secondary{0.580f, 0.639f, 0.722f, 1.00f};       // #94A3B8
    Vec4 text_muted{0.420f, 0.467f, 0.533f, 1.00f};           // #6B7788
    Vec4 status_nominal{0.133f, 0.773f, 0.369f, 1.00f};       // #22C55E
    Vec4 status_warning{0.961f, 0.620f, 0.043f, 1.00f};       // #F59E0B
    Vec4 status_error{0.937f, 0.267f, 0.267f, 1.00f};         // #EF4444
};

struct PanelLayout {
    bool visible{true};
    f32 width{260.0f};
    f32 height{220.0f};
};

// Multi-panel CFD workstation layout: Left Hierarchy, Center Viewport, Right Inspector, Bottom Dock
struct WorkstationLayout {
    f32 top_toolbar_height{36.0f};
    f32 status_bar_height{24.0f};
    f32 panel_padding{10.0f};
    f32 corner_radius{3.0f};
    f32 border_thickness{1.0f};
    bool tabular_monospace_metrics{true};
    PanelLayout left_hierarchy{true, 260.0f, 0.0f};
    PanelLayout right_inspector{true, 310.0f, 0.0f};
    PanelLayout bottom_dock{true, 0.0f, 190.0f}; // Timeline / Convergence Plots / Logs
};

struct UITheme {
    ColorPalette colors{};
    WorkstationLayout layout{};
};

} // namespace aqua::ui
