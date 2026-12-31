#include "vulkan/vk_buffer.hpp"
#include "vulkan/vk_context.hpp"
#include "core/logger.hpp"
#include <cstring>
#include <utility>

namespace aqua {

VkBufferWrapper::~VkBufferWrapper() {
    destroy();
}

VkBufferWrapper::VkBufferWrapper(VkBufferWrapper&& other) noexcept
    : device_(std::exchange(other.device_, VK_NULL_HANDLE)),
      buffer_(std::exchange(other.buffer_, VK_NULL_HANDLE)),
      memory_(std::exchange(other.memory_, VK_NULL_HANDLE)),
      size_(std::exchange(other.size_, 0)),
      mapped_(std::exchange(other.mapped_, nullptr)) {}

VkBufferWrapper& VkBufferWrapper::operator=(VkBufferWrapper&& other) noexcept {
    if (this != &other) {
        destroy();
        device_ = std::exchange(other.device_, VK_NULL_HANDLE);
        buffer_ = std::exchange(other.buffer_, VK_NULL_HANDLE);
        memory_ = std::exchange(other.memory_, VK_NULL_HANDLE);
        size_ = std::exchange(other.size_, 0);
        mapped_ = std::exchange(other.mapped_, nullptr);
    }
    return *this;
}

bool VkBufferWrapper::create(const VkContext& ctx,
                             VkDeviceSize size,
                             VkBufferUsageFlags usage,
                             VkMemoryPropertyFlags properties) {
    destroy();
    device_ = ctx.device();
    size_ = size;

    VkBufferCreateInfo bci{};
    bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size = size;
    bci.usage = usage;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(device_, &bci, nullptr, &buffer_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("VkBuffer", "Failed to create buffer.");
        return false;
    }

    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(device_, buffer_, &req);

    VkMemoryAllocateInfo mai{};
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits, properties);

    if (vkAllocateMemory(device_, &mai, nullptr, &memory_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("VkBuffer", "Failed to allocate buffer memory.");
        destroy();
        return false;
    }

    vkBindBufferMemory(device_, buffer_, memory_, 0);
    return true;
}

void VkBufferWrapper::destroy() {
    if (device_ == VK_NULL_HANDLE) return;
    unmap();
    if (buffer_ != VK_NULL_HANDLE) {
        vkDestroyBuffer(device_, buffer_, nullptr);
        buffer_ = VK_NULL_HANDLE;
    }
    if (memory_ != VK_NULL_HANDLE) {
        vkFreeMemory(device_, memory_, nullptr);
        memory_ = VK_NULL_HANDLE;
    }
    size_ = 0;
    device_ = VK_NULL_HANDLE;
}

void* VkBufferWrapper::map() {
    if (!mapped_ && memory_ != VK_NULL_HANDLE) {
        vkMapMemory(device_, memory_, 0, size_, 0, &mapped_);
    }
    return mapped_;
}

void VkBufferWrapper::unmap() {
    if (mapped_ && memory_ != VK_NULL_HANDLE) {
        vkUnmapMemory(device_, memory_);
        mapped_ = nullptr;
    }
}

void VkBufferWrapper::upload(const void* data, VkDeviceSize size, VkDeviceSize offset) {
    bool was_mapped = (mapped_ != nullptr);
    void* ptr = map();
    std::memcpy(static_cast<u8*>(ptr) + offset, data, static_cast<usize>(size));
    if (!was_mapped) {
        unmap();
    }
}

} // namespace aqua
