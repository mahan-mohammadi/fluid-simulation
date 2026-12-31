#include "core/config.hpp"
#include "core/logger.hpp"
#include "core/profiler.hpp"
#include "vulkan/vk_context.hpp"
#include "vulkan/vk_swapchain.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

int main() {
    aqua::AppConfig config;
    AQUA_LOG_INFO("Aqua", "Starting ", config.window.title);

    if (!glfwInit()) {
        AQUA_LOG_ERROR("Aqua", "Failed to initialize GLFW.");
        return 1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, config.window.resizable ? GLFW_TRUE : GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(
        static_cast<int>(config.window.width),
        static_cast<int>(config.window.height),
        config.window.title.c_str(),
        nullptr,
        nullptr);

    if (!window) {
        AQUA_LOG_ERROR("Aqua", "Failed to create GLFW window.");
        glfwTerminate();
        return 1;
    }

    aqua::VkContext vk_ctx;
    if (!vk_ctx.init(window, config.window.title.c_str())) {
        AQUA_LOG_WARN("Aqua", "Vulkan context initialization failed (headless/no-GPU environment?). Exiting cleanly.");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 0;
    }

    aqua::VkSwapchain swapchain;
    if (!swapchain.create(vk_ctx, window, config.window.vsync)) {
        AQUA_LOG_ERROR("Aqua", "Failed to create swapchain.");
        vk_ctx.shutdown();
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    AQUA_LOG_INFO("Aqua", "Initialized swapchain (", swapchain.extent().width, "x", swapchain.extent().height,
                  ", ", swapchain.image_count(), " images).");

    while (!glfwWindowShouldClose(window)) {
        AQUA_PROFILE_SCOPE("frame");
        glfwPollEvents();
    }

    vk_ctx.wait_idle();
    swapchain.destroy();
    vk_ctx.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
