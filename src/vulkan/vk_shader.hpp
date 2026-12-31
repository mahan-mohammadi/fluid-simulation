#pragma once

#include "core/types.hpp"
#include <vulkan/vulkan.h>
#include <string>
#include <vector>

namespace aqua {

class VkShader {
public:
    VkShader() = default;
    ~VkShader();

    VkShader(const VkShader&) = delete;
    VkShader& operator=(const VkShader&) = delete;

    bool load_from_file(VkDevice device, const std::string& path);
    bool load_from_spv(VkDevice device, const std::vector<u32>& spv_code);
    void destroy();

    [[nodiscard]] VkShaderModule handle() const noexcept { return module_; }
    [[nodiscard]] bool valid() const noexcept { return module_ != VK_NULL_HANDLE; }

private:
    VkDevice device_{VK_NULL_HANDLE};
    VkShaderModule module_{VK_NULL_HANDLE};
};

} // namespace aqua
