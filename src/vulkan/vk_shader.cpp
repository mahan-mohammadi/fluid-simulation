#include "vulkan/vk_shader.hpp"
#include "core/logger.hpp"
#include <fstream>

namespace aqua {

VkShader::~VkShader() {
    destroy();
}

bool VkShader::load_from_file(VkDevice device, const std::string& path) {
    std::ifstream file(path, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        AQUA_LOG_ERROR("VkShader", "Failed to open shader file: ", path);
        return false;
    }
    const auto file_size = static_cast<usize>(file.tellg());
    if (file_size == 0 || (file_size % sizeof(u32)) != 0) {
        AQUA_LOG_ERROR("VkShader", "Invalid SPIR-V file size: ", path);
        return false;
    }
    std::vector<u32> code(file_size / sizeof(u32));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(code.data()), static_cast<std::streamsize>(file_size));
    return load_from_spv(device, code);
}

bool VkShader::load_from_spv(VkDevice device, const std::vector<u32>& spv_code) {
    destroy();
    device_ = device;

    VkShaderModuleCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = spv_code.size() * sizeof(u32);
    ci.pCode = spv_code.data();

    if (vkCreateShaderModule(device_, &ci, nullptr, &module_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("VkShader", "Failed to create VkShaderModule.");
        return false;
    }
    return true;
}

void VkShader::destroy() {
    if (device_ != VK_NULL_HANDLE && module_ != VK_NULL_HANDLE) {
        vkDestroyShaderModule(device_, module_, nullptr);
        module_ = VK_NULL_HANDLE;
    }
    device_ = VK_NULL_HANDLE;
}

} // namespace aqua
