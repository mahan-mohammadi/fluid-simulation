#pragma once

#include "core/types.hpp"
#include <vulkan/vulkan.h>
#include <vector>

namespace aqua {

class VkPipelineWrapper {
public:
    VkPipelineWrapper() = default;
    ~VkPipelineWrapper();

    VkPipelineWrapper(const VkPipelineWrapper&) = delete;
    VkPipelineWrapper& operator=(const VkPipelineWrapper&) = delete;

    bool create_compute(VkDevice device,
                        VkShaderModule comp_shader,
                        const std::vector<VkDescriptorSetLayout>& set_layouts,
                        const std::vector<VkPushConstantRange>& push_constants = {});

    bool create_graphics(VkDevice device,
                         VkRenderPass render_pass,
                         VkShaderModule vert_shader,
                         VkShaderModule frag_shader,
                         const std::vector<VkDescriptorSetLayout>& set_layouts,
                         const std::vector<VkPushConstantRange>& push_constants = {},
                         VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                         VkExtent2D extent = {1280, 720});

    void destroy();

    [[nodiscard]] VkPipeline handle() const noexcept { return pipeline_; }
    [[nodiscard]] VkPipelineLayout layout() const noexcept { return layout_; }
    [[nodiscard]] bool valid() const noexcept { return pipeline_ != VK_NULL_HANDLE; }

private:
    VkDevice device_{VK_NULL_HANDLE};
    VkPipelineLayout layout_{VK_NULL_HANDLE};
    VkPipeline pipeline_{VK_NULL_HANDLE};
};

} // namespace aqua
