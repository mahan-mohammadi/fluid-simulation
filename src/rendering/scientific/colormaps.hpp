#pragma once

#include "core/types.hpp"

#include <algorithm>
#include <array>
#include <string_view>

namespace aqua::rendering {

enum class Colormap : u32 {
    Viridis = 0,
    Inferno = 1,
    Plasma = 2,
    Coolwarm = 3
};

struct ScalarLegend {
    std::string_view label{"Velocity Magnitude"};
    std::string_view unit{"m/s"};
    f32 min_value{0.0f};
    f32 max_value{5.0f};
    Colormap colormap{Colormap::Viridis};
    bool logarithmic{false};
};

inline std::string_view colormap_name(Colormap map) noexcept {
    switch (map) {
        case Colormap::Viridis:  return "Viridis";
        case Colormap::Inferno:  return "Inferno";
        case Colormap::Plasma:   return "Plasma";
        case Colormap::Coolwarm: return "Coolwarm";
    }
    return "Viridis";
}

namespace detail {

template <usize N>
inline Vec3 sample_lut(const std::array<Vec3, N>& lut, f32 t) noexcept {
    const f32 clamped = std::clamp(t, 0.0f, 1.0f);
    const f32 scaled = clamped * static_cast<f32>(N - 1);
    const usize idx0 = static_cast<usize>(scaled);
    const usize idx1 = std::min(idx0 + 1, N - 1);
    const f32 frac = scaled - static_cast<f32>(idx0);
    return glm::mix(lut[idx0], lut[idx1], frac);
}

inline constexpr std::array<Vec3, 5> kViridis = {
    Vec3(0.2670f, 0.0049f, 0.3294f),
    Vec3(0.2297f, 0.3224f, 0.5457f),
    Vec3(0.1276f, 0.5669f, 0.5506f),
    Vec3(0.3692f, 0.7889f, 0.3829f),
    Vec3(0.9932f, 0.9062f, 0.1439f)
};

inline constexpr std::array<Vec3, 5> kInferno = {
    Vec3(0.0015f, 0.0005f, 0.0139f),
    Vec3(0.2582f, 0.0386f, 0.4064f),
    Vec3(0.5783f, 0.1480f, 0.4044f),
    Vec3(0.8650f, 0.3168f, 0.2261f),
    Vec3(0.9884f, 0.9984f, 0.6449f)
};

inline constexpr std::array<Vec3, 5> kPlasma = {
    Vec3(0.0504f, 0.0298f, 0.5280f),
    Vec3(0.4176f, 0.0006f, 0.6584f),
    Vec3(0.6928f, 0.1651f, 0.5645f),
    Vec3(0.8814f, 0.3925f, 0.3832f),
    Vec3(0.9400f, 0.9752f, 0.1313f)
};

inline constexpr std::array<Vec3, 5> kCoolwarm = {
    Vec3(0.2298f, 0.2987f, 0.7537f),
    Vec3(0.4902f, 0.6196f, 0.9412f),
    Vec3(0.8650f, 0.8650f, 0.8650f),
    Vec3(0.9451f, 0.5569f, 0.4431f),
    Vec3(0.7057f, 0.0156f, 0.1490f)
};

} // namespace detail

inline Vec3 sample_colormap(Colormap map, f32 t) noexcept {
    switch (map) {
        case Colormap::Viridis:  return detail::sample_lut(detail::kViridis, t);
        case Colormap::Inferno:  return detail::sample_lut(detail::kInferno, t);
        case Colormap::Plasma:   return detail::sample_lut(detail::kPlasma, t);
        case Colormap::Coolwarm: return detail::sample_lut(detail::kCoolwarm, t);
    }
    return detail::sample_lut(detail::kViridis, t);
}

inline f32 normalize_scalar(f32 value, f32 min_val, f32 max_val) noexcept {
    const f32 denom = (max_val - min_val);
    if (denom <= 1e-8f) {
        return 0.0f;
    }
    return std::clamp((value - min_val) / denom, 0.0f, 1.0f);
}

} // namespace aqua::rendering
