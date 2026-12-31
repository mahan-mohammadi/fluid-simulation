#pragma once

#include "core/types.hpp"

namespace aqua::ui {

// Deep navy/black + bright cyan/electric-blue visual identity
struct ColorPalette {
    Vec4 background_obsidian{0.018f, 0.028f, 0.052f, 0.94f};
    Vec4 panel_navy{0.032f, 0.055f, 0.102f, 0.86f};
    Vec4 panel_border{0.110f, 0.420f, 0.620f, 0.45f};
    Vec4 accent_cyan{0.000f, 0.880f, 1.000f, 1.00f};
    Vec4 accent_electric_blue{0.120f, 0.560f, 1.000f, 1.00f};
    Vec4 text_primary{0.930f, 0.965f, 1.000f, 1.00f};
    Vec4 text_secondary{0.580f, 0.700f, 0.840f, 1.00f};
    Vec4 status_ok{0.140f, 0.920f, 0.640f, 1.00f};
    Vec4 status_warn{1.000f, 0.740f, 0.160f, 1.00f};
};

struct LayoutMetrics {
    f32 panel_padding{14.0f};
    f32 corner_radius{8.0f};
    f32 sidebar_width{310.0f};
    f32 hud_bar_height{42.0f};
    f32 card_spacing{12.0f};
};

struct UITheme {
    ColorPalette colors{};
    LayoutMetrics layout{};
};

} // namespace aqua::ui
