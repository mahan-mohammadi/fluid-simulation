#pragma once

#include "core/types.hpp"
#include <vulkan/vulkan.h>

namespace aqua {

class VkContext;

class VkBufferWrapper {
public:
    VkBufferWrapper() = default;
    ~VkBufferWrapper();

    VkBufferWrapper(const VkBufferWrapper&) = delete;
    VkBufferWrapper& operator=(const VkBufferWrapper&) = delete;
    VkBufferWrapper(VkBufferWrapper&& other) noexcept;
    VkBufferWrapper& operator=(VkBufferWrapper&& other) noexcept;

    bool create(const VkContext& ctx,
                VkDeviceSize size,
                VkBufferUsageFlags usage,
                VkMemoryPropertyFlags properties);
    void destroy();

    void* map();
    void unmap();
    void upload(const void* data, VkDeviceSize size, VkDeviceSize offset = 0);

    [[nodiscard]] VkBuffer handle() const noexcept { return buffer_; }
    [[nodiscard]] VkDeviceMemory memory() const noexcept { return memory_; }
    [[nodiscard]] VkDeviceSize size() const noexcept { return size_; }

private:
    VkDevice device_{VK_NULL_HANDLE};
    VkBuffer buffer_{VK_NULL_HANDLE};
    VkDeviceMemory memory_{VK_NULL_HANDLE};
    VkDeviceSize size_{0};
    void* mapped_{nullptr};
};

} // namespace aqua
