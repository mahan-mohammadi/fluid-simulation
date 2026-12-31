#pragma once

#include "core/types.hpp"
#include <vulkan/vulkan.h>
#include <vector>

struct GLFWwindow;

namespace aqua {

class VkContext;

class VkSwapchain {
public:
    VkSwapchain() = default;
    ~VkSwapchain();

    VkSwapchain(const VkSwapchain&) = delete;
    VkSwapchain& operator=(const VkSwapchain&) = delete;

    bool create(const VkContext& ctx, GLFWwindow* window, bool vsync = true);
    bool recreate(const VkContext& ctx, GLFWwindow* window, bool vsync = true);
    void destroy();

    [[nodiscard]] VkSwapchainKHR handle() const noexcept { return swapchain_; }
    [[nodiscard]] VkFormat format() const noexcept { return format_; }
    [[nodiscard]] VkExtent2D extent() const noexcept { return extent_; }
    [[nodiscard]] const std::vector<VkImage>& images() const noexcept { return images_; }
    [[nodiscard]] const std::vector<VkImageView>& image_views() const noexcept { return image_views_; }
    [[nodiscard]] u32 image_count() const noexcept { return static_cast<u32>(images_.size()); }

private:
    VkSurfaceFormatKHR choose_surface_format(const std::vector<VkSurfaceFormatKHR>& formats) const;
    VkPresentModeKHR choose_present_mode(const std::vector<VkPresentModeKHR>& modes, bool vsync) const;
    VkExtent2D choose_extent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window) const;

    VkDevice device_{VK_NULL_HANDLE};
    VkSwapchainKHR swapchain_{VK_NULL_HANDLE};
    VkFormat format_{VK_FORMAT_UNDEFINED};
    VkExtent2D extent_{0, 0};
    std::vector<VkImage> images_{};
    std::vector<VkImageView> image_views_{};
};

} // namespace aqua
