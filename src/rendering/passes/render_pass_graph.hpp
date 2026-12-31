#pragma once

#include "core/types.hpp"

#include <functional>
#include <string>
#include <vector>

namespace aqua::rendering {

enum class RenderPassId {
    ShadowEnvironment,
    FluidDepth,
    FluidThickness,
    BilateralSmooth,
    FluidComposite,
    BloomExtract,
    ToneMap,
    DebugParticles
};

enum class DebugVisualizationMode {
    None = 0,
    Velocity = 1,
    Density = 2,
    Pressure = 3,
    Normal = 4
};

struct RenderPassNode {
    RenderPassId id{RenderPassId::FluidComposite};
    std::string name{};
    bool enabled{true};
    bool is_fullscreen{false};
    u32 width{1280};
    u32 height{720};
    std::vector<RenderPassId> dependencies{};
    std::function<void()> execute_callback{};
};

struct RenderGraphConfig {
    u32 viewport_width{1280};
    u32 viewport_height{720};
    bool enable_shadows{true};
    bool enable_bilateral_smooth{true};
    bool enable_bloom{true};
    u32 bilateral_iterations{2};
    f32 bilateral_filter_radius{8.0f};
    f32 bilateral_blur_depth_falloff{0.12f};
    DebugVisualizationMode debug_mode{DebugVisualizationMode::None};
};

class RenderPassGraph {
public:
    RenderPassGraph() = default;

    void build_default_pipeline(const RenderGraphConfig& config);
    void resize(u32 width, u32 height);

    void set_pass_enabled(RenderPassId id, bool enabled);
    [[nodiscard]] bool is_pass_enabled(RenderPassId id) const noexcept;

    void set_pass_callback(RenderPassId id, std::function<void()> callback);

    [[nodiscard]] const std::vector<RenderPassNode>& passes() const noexcept { return passes_; }
    [[nodiscard]] const RenderPassNode* find_pass(RenderPassId id) const noexcept;

    void execute() const;

    [[nodiscard]] static std::string_view pass_name(RenderPassId id) noexcept;

private:
    RenderPassNode* find_pass_mutable(RenderPassId id) noexcept;

    RenderGraphConfig config_{};
    std::vector<RenderPassNode> passes_{};
};

} // namespace aqua::rendering
