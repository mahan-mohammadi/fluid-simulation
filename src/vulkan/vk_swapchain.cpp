#include "vulkan/vk_swapchain.hpp"
#include "vulkan/vk_context.hpp"
#include "core/logger.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <algorithm>
#include <limits>

namespace aqua {

VkSwapchain::~VkSwapchain() {
    destroy();
}

bool VkSwapchain::create(const VkContext& ctx, GLFWwindow* window, bool vsync) {
    device_ = ctx.device();
    auto physical = ctx.physical_device();
    auto surface = ctx.surface();

    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps);

    u32 fmt_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &fmt_count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(fmt_count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &fmt_count, formats.data());

    u32 mode_count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &mode_count, nullptr);
    std::vector<VkPresentModeKHR> modes(mode_count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &mode_count, modes.data());

    auto surf_fmt = choose_surface_format(formats);
    auto present_mode = choose_present_mode(modes, vsync);
    extent_ = choose_extent(caps, window);
    format_ = surf_fmt.format;

    u32 img_count = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && img_count > caps.maxImageCount) {
        img_count = caps.maxImageCount;
    }

    VkSwapchainCreateInfoKHR ci{};
    ci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    ci.surface = surface;
    ci.minImageCount = img_count;
    ci.imageFormat = surf_fmt.format;
    ci.imageColorSpace = surf_fmt.colorSpace;
    ci.imageExtent = extent_;
    ci.imageArrayLayers = 1;
    ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    const auto& qf = ctx.queue_families();
    u32 indices[] = {qf.graphics.value(), qf.present.value()};
    if (qf.graphics != qf.present) {
        ci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        ci.queueFamilyIndexCount = 2;
        ci.pQueueFamilyIndices = indices;
    } else {
        ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    ci.preTransform = caps.currentTransform;
    ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    ci.presentMode = present_mode;
    ci.clipped = VK_TRUE;

    if (vkCreateSwapchainKHR(device_, &ci, nullptr, &swapchain_) != VK_SUCCESS) {
        AQUA_LOG_ERROR("VkSwapchain", "Failed to create swapchain.");
        return false;
    }

    vkGetSwapchainImagesKHR(device_, swapchain_, &img_count, nullptr);
    images_.resize(img_count);
    vkGetSwapchainImagesKHR(device_, swapchain_, &img_count, images_.data());

    image_views_.resize(img_count);
    for (u32 i = 0; i < img_count; ++i) {
        VkImageViewCreateInfo ivci{};
        ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        ivci.image = images_[i];
        ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        ivci.format = format_;
        ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        ivci.subresourceRange.baseMipLevel = 0;
        ivci.subresourceRange.levelCount = 1;
        ivci.subresourceRange.baseArrayLayer = 0;
        ivci.subresourceRange.layerCount = 1;
        if (vkCreateImageView(device_, &ivci, nullptr, &image_views_[i]) != VK_SUCCESS) {
            AQUA_LOG_ERROR("VkSwapchain", "Failed to create swapchain image view.");
            destroy();
            return false;
        }
    }

    return true;
}

bool VkSwapchain::recreate(const VkContext& ctx, GLFWwindow* window, bool vsync) {
    ctx.wait_idle();
    destroy();
    return create(ctx, window, vsync);
}

void VkSwapchain::destroy() {
    if (device_ == VK_NULL_HANDLE) return;
    for (auto view : image_views_) {
        vkDestroyImageView(device_, view, nullptr);
    }
    image_views_.clear();
    images_.clear();
    if (swapchain_ != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(device_, swapchain_, nullptr);
        swapchain_ = VK_NULL_HANDLE;
    }
    device_ = VK_NULL_HANDLE;
}

VkSurfaceFormatKHR VkSwapchain::choose_surface_format(const std::vector<VkSurfaceFormatKHR>& formats) const {
    for (const auto& f : formats) {
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return f;
        }
    }
    return formats.front();
}

VkPresentModeKHR VkSwapchain::choose_present_mode(const std::vector<VkPresentModeKHR>& modes, bool vsync) const {
    if (!vsync) {
        for (auto m : modes) {
            if (m == VK_PRESENT_MODE_MAILBOX_KHR) return m;
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D VkSwapchain::choose_extent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window) const {
    if (caps.currentExtent.width != std::numeric_limits<u32>::max()) {
        return caps.currentExtent;
    }
    int w = 0, h = 0;
    glfwGetFramebufferSize(window, &w, &h);
    VkExtent2D extent{static_cast<u32>(w), static_cast<u32>(h)};
    extent.width = std::clamp(extent.width, caps.minImageExtent.width, caps.maxImageExtent.width);
    extent.height = std::clamp(extent.height, caps.minImageExtent.height, caps.maxImageExtent.height);
    return extent;
}

} // namespace aqua
