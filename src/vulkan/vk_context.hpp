#pragma once

#include "core/types.hpp"
#include <vulkan/vulkan.h>
#include <optional>
#include <vector>

struct GLFWwindow;

namespace aqua {

struct QueueFamilyIndices {
    std::optional<u32> graphics;
    std::optional<u32> present;
    std::optional<u32> compute;

    [[nodiscard]] bool is_complete() const noexcept {
        return graphics.has_value() && present.has_value() && compute.has_value();
    }
};

class VkContext {
public:
    VkContext() = default;
    ~VkContext();

    VkContext(const VkContext&) = delete;
    VkContext& operator=(const VkContext&) = delete;

    bool init(GLFWwindow* window, const char* app_name = "Aqua");
    void shutdown();

    [[nodiscard]] VkInstance instance() const noexcept { return instance_; }
    [[nodiscard]] VkPhysicalDevice physical_device() const noexcept { return physical_device_; }
    [[nodiscard]] VkDevice device() const noexcept { return device_; }
    [[nodiscard]] VkSurfaceKHR surface() const noexcept { return surface_; }
    [[nodiscard]] VkQueue graphics_queue() const noexcept { return graphics_queue_; }
    [[nodiscard]] VkQueue present_queue() const noexcept { return present_queue_; }
    [[nodiscard]] VkQueue compute_queue() const noexcept { return compute_queue_; }
    [[nodiscard]] VkCommandPool command_pool() const noexcept { return command_pool_; }
    [[nodiscard]] const QueueFamilyIndices& queue_families() const noexcept { return queue_families_; }

    [[nodiscard]] u32 find_memory_type(u32 type_filter, VkMemoryPropertyFlags properties) const;
    [[nodiscard]] VkCommandBuffer begin_single_time_commands() const;
    void end_single_time_commands(VkCommandBuffer cmd) const;
    void wait_idle() const;

private:
    bool create_instance(const char* app_name);
    bool create_surface(GLFWwindow* window);
    bool pick_physical_device();
    bool create_logical_device();
    bool create_command_pool();

    QueueFamilyIndices find_queue_families(VkPhysicalDevice device) const;
    bool check_device_extension_support(VkPhysicalDevice device) const;

    VkInstance instance_{VK_NULL_HANDLE};
    VkDebugUtilsMessengerEXT debug_messenger_{VK_NULL_HANDLE};
    VkSurfaceKHR surface_{VK_NULL_HANDLE};
    VkPhysicalDevice physical_device_{VK_NULL_HANDLE};
    VkDevice device_{VK_NULL_HANDLE};
    VkQueue graphics_queue_{VK_NULL_HANDLE};
    VkQueue present_queue_{VK_NULL_HANDLE};
    VkQueue compute_queue_{VK_NULL_HANDLE};
    VkCommandPool command_pool_{VK_NULL_HANDLE};
    QueueFamilyIndices queue_families_{};
};

} // namespace aqua
