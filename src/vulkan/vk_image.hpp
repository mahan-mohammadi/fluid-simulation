#pragma once

#include "core/types.hpp"
#include <vulkan/vulkan.h>

namespace aqua {

class VkContext;

class VkImageWrapper {
public:
    VkImageWrapper() = default;
    ~VkImageWrapper();

    VkImageWrapper(const VkImageWrapper&) = delete;
    VkImageWrapper& operator=(const VkImageWrapper&) = delete;
    VkImageWrapper(VkImageWrapper&& other) noexcept;
    VkImageWrapper& operator=(VkImageWrapper&& other) noexcept;

    bool create(const VkContext& ctx,
                u32 width,
                u32 height,
                VkFormat format,
                VkImageUsageFlags usage,
                VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT,
                VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    void destroy();

    [[nodiscard]] VkImage handle() const noexcept { return image_; }
    [[nodiscard]] VkImageView view() const noexcept { return view_; }
    [[nodiscard]] VkDeviceMemory memory() const noexcept { return memory_; }
    [[nodiscard]] VkFormat format() const noexcept { return format_; }
    [[nodiscard]] u32 width() const noexcept { return width_; }
    [[nodiscard]] u32 height() const noexcept { return height_; }

private:
    VkDevice device_{VK_NULL_HANDLE};
    VkImage image_{VK_NULL_HANDLE};
    VkDeviceMemory memory_{VK_NULL_HANDLE};
    VkImageView view_{VK_NULL_HANDLE};
    VkFormat format_{VK_FORMAT_UNDEFINED};
    u32 width_{0};
    u32 height_{0};
};

} // namespace aqua
