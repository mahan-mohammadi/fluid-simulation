#include "rendering/passes/render_pass_graph.hpp"

#include "core/logger.hpp"

namespace aqua::rendering {

std::string_view RenderPassGraph::pass_name(RenderPassId id) noexcept {
    switch (id) {
        case RenderPassId::ShadowEnvironment: return "Shadow & Environment";
        case RenderPassId::FluidDepth:        return "Fluid Depth";
        case RenderPassId::FluidThickness:    return "Fluid Thickness";
        case RenderPassId::BilateralSmooth:   return "Bilateral Depth Smooth";
        case RenderPassId::FluidComposite:    return "Fluid Surface Composite";
        case RenderPassId::BloomExtract:      return "HDR Bloom Extract";
        case RenderPassId::ToneMap:           return "ACES Tone Mapping";
        case RenderPassId::DebugParticles:    return "Debug Particles";
    }
    return "Unknown Pass";
}

void RenderPassGraph::build_default_pipeline(const RenderGraphConfig& config) {
    config_ = config;
    passes_.clear();
    passes_.reserve(8);

    const u32 w = config.viewport_width;
    const u32 h = config.viewport_height;
    const u32 half_w = w > 1 ? w / 2 : 1;
    const u32 half_h = h > 1 ? h / 2 : 1;

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::ShadowEnvironment,
        .name = std::string(pass_name(RenderPassId::ShadowEnvironment)),
        .enabled = config.enable_shadows,
        .is_fullscreen = false,
        .width = 2048,
        .height = 2048,
        .dependencies = {}
    });

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::FluidDepth,
        .name = std::string(pass_name(RenderPassId::FluidDepth)),
        .enabled = true,
        .is_fullscreen = false,
        .width = w,
        .height = h,
        .dependencies = {}
    });

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::FluidThickness,
        .name = std::string(pass_name(RenderPassId::FluidThickness)),
        .enabled = true,
        .is_fullscreen = false,
        .width = half_w,
        .height = half_h,
        .dependencies = {}
    });

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::BilateralSmooth,
        .name = std::string(pass_name(RenderPassId::BilateralSmooth)),
        .enabled = config.enable_bilateral_smooth,
        .is_fullscreen = true,
        .width = w,
        .height = h,
        .dependencies = {RenderPassId::FluidDepth}
    });

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::FluidComposite,
        .name = std::string(pass_name(RenderPassId::FluidComposite)),
        .enabled = true,
        .is_fullscreen = true,
        .width = w,
        .height = h,
        .dependencies = {
            RenderPassId::ShadowEnvironment,
            RenderPassId::BilateralSmooth,
            RenderPassId::FluidThickness
        }
    });

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::BloomExtract,
        .name = std::string(pass_name(RenderPassId::BloomExtract)),
        .enabled = config.enable_bloom,
        .is_fullscreen = true,
        .width = half_w,
        .height = half_h,
        .dependencies = {RenderPassId::FluidComposite}
    });

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::ToneMap,
        .name = std::string(pass_name(RenderPassId::ToneMap)),
        .enabled = true,
        .is_fullscreen = true,
        .width = w,
        .height = h,
        .dependencies = {
            RenderPassId::FluidComposite,
            RenderPassId::BloomExtract
        }
    });

    passes_.push_back(RenderPassNode{
        .id = RenderPassId::DebugParticles,
        .name = std::string(pass_name(RenderPassId::DebugParticles)),
        .enabled = config.debug_mode != DebugVisualizationMode::None,
        .is_fullscreen = false,
        .width = w,
        .height = h,
        .dependencies = {RenderPassId::ToneMap}
    });

    AQUA_LOG_INFO("RenderGraph", "Built default pipeline with ", passes_.size(),
                  " passes (", w, "x", h, ")");
}

void RenderPassGraph::resize(u32 width, u32 height) {
    config_.viewport_width = width;
    config_.viewport_height = height;
    const u32 half_w = width > 1 ? width / 2 : 1;
    const u32 half_h = height > 1 ? height / 2 : 1;

    for (auto& pass : passes_) {
        if (pass.id == RenderPassId::ShadowEnvironment) {
            continue;
        }
        if (pass.id == RenderPassId::FluidThickness || pass.id == RenderPassId::BloomExtract) {
            pass.width = half_w;
            pass.height = half_h;
        } else {
            pass.width = width;
            pass.height = height;
        }
    }
}

void RenderPassGraph::set_pass_enabled(RenderPassId id, bool enabled) {
    if (auto* pass = find_pass_mutable(id)) {
        pass->enabled = enabled;
    }
}

bool RenderPassGraph::is_pass_enabled(RenderPassId id) const noexcept {
    if (const auto* pass = find_pass(id)) {
        return pass->enabled;
    }
    return false;
}

void RenderPassGraph::set_pass_callback(RenderPassId id, std::function<void()> callback) {
    if (auto* pass = find_pass_mutable(id)) {
        pass->execute_callback = std::move(callback);
    }
}

const RenderPassNode* RenderPassGraph::find_pass(RenderPassId id) const noexcept {
    for (const auto& pass : passes_) {
        if (pass.id == id) {
            return &pass;
        }
    }
    return nullptr;
}

RenderPassNode* RenderPassGraph::find_pass_mutable(RenderPassId id) noexcept {
    for (auto& pass : passes_) {
        if (pass.id == id) {
            return &pass;
        }
    }
    return nullptr;
}

void RenderPassGraph::execute() const {
    for (const auto& pass : passes_) {
        if (!pass.enabled) {
            continue;
        }
        if (pass.execute_callback) {
            pass.execute_callback();
        }
    }
}

} // namespace aqua::rendering
