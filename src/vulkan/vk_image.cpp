#include "vulkan/vk_image.hpp"
#include "vulkan/vk_context.hpp"
#include "core/logger.hpp"
#include <utility>

namespace aqua {

VkImageWrapper::~VkImageWrapper() {
    destroy();
}

VkImageWrapper::VkImageWrapper(VkImageWrapper&& other) noexcept
    : device_(std::exchange(other.device_, VK_NULL_HANDLE)),
      image_(std::exchange(other.image_, VK_NULL_HANDLE)),
      memory_(std::exchange(other.memory_, VK_NULL_HANDLE)),
      view_(std::exchange(other.view_, VK_NULL_HANDLE)),
      format_(std::exchange(other.format_, VK_FORMAT_UNDEFINED)),
      width_(std::exchange(other.width_, 0)),
      height_(std::exchange(other.height_, 0)) {}

VkImageWrapper& VkImageWrapper::operator=(VkImageWrapper&& other) noexcept {
    if (this != &other) {
        destroy();
        device_ = std::exchange(other.device_, VK_NULL_HANDLE);
        image_ = std::exchange(other.image_, VK_NULL_HANDLE);
        memory_ = std::exchange(other.memory_, VK_NULL_HANDLE);
        view_ = std::exchange(other.view_, VK_NULL_HANDLE);
        format_ = std::exchange(other.format_, VK_FORMAT_UNDEFINED);
        width_ = std::exchange(other.width_, 0);
        height_ = std::exchange(other.height_, 0);
    }
    return *this;
}

bool VkImageWrapper::create(const VkContext& ctx,
                            u32 width,
                            u32 height,
                            VkFormat format,
                            VkImageUsageFlags usage,
                            VkImageAspectFlags aspect,
                            VkMemoryPropertyFlags properties) {
    destroy();
    device_ = ctx.device();
    width_ = width;
    height_ = height;
    format_ = format;

    VkImageCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.extent = {width, height, 1};
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.format = format;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    ici.usage = usage;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateImage(device_, &ici, nullptr, &image_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("VkImage", "Failed to create image.");
        return false;
    }

    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(device_, image_, &req);

    VkMemoryAllocateInfo mai{};
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits, properties);

    if (vkAllocateMemory(device_, &mai, nullptr, &memory_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("VkImage", "Failed to allocate image memory.");
        destroy();
        return false;
    }

    vkBindImageMemory(device_, image_, memory_, 0);

    VkImageViewCreateInfo ivci{};
    ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ivci.image = image_;
    ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    ivci.format = format;
    ivci.subresourceRange.aspectMask = aspect;
    ivci.subresourceRange.baseMipLevel = 0;
    ivci.subresourceRange.levelCount = 1;
    ivci.subresourceRange.baseArrayLayer = 0;
    ivci.subresourceRange.layerCount = 1;

    if (vkCreateImageView(device_, &ivci, nullptr, &view_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("VkImage", "Failed to create image view.");
        destroy();
        return false;
    }

    return true;
}

void VkImageWrapper::destroy() {
    if (device_ == VK_NULL_HANDLE) return;
    if (view_ != VK_NULL_HANDLE) {
        vkDestroyImageView(device_, view_, nullptr);
        view_ = VK_NULL_HANDLE;
    }
    if (image_ != VK_NULL_HANDLE) {
        vkDestroyImage(device_, image_, nullptr);
        image_ = VK_NULL_HANDLE;
    }
    if (memory_ != VK_NULL_HANDLE) {
        vkFreeMemory(device_, memory_, nullptr);
        memory_ = VK_NULL_HANDLE;
    }
    device_ = VK_NULL_HANDLE;
}

} // namespace aqua
