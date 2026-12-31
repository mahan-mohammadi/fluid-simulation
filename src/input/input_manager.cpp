#include "input/input_manager.hpp"

#include <GLFW/glfw3.h>

namespace aqua {

void InputManager::attach_window(GLFWwindow* window) {
    m_window = window;
    m_first_pointer = true;
}

void InputManager::poll() {
    if (!m_window) {
        return;
    }

    double xpos = 0.0;
    double ypos = 0.0;
    glfwGetCursorPos(m_window, &xpos, &ypos);
    inject_pointer_move(static_cast<f32>(xpos), static_cast<f32>(ypos));

    m_interaction.pointer_active =
        glfwGetMouseButton(m_window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
}

void InputManager::clear_frame_deltas() {
    m_interaction.pointer_delta = Vec2{0.0f};
    m_interaction.scroll_delta = Vec2{0.0f};
    m_actions = InputActions{};
}

bool InputManager::is_key_down(i32 glfw_key) const {
    if (!m_window) {
        return false;
    }
    return glfwGetKey(m_window, glfw_key) == GLFW_PRESS;
}

bool InputManager::is_mouse_button_down(i32 glfw_button) const {
    if (!m_window) {
        return false;
    }
    return glfwGetMouseButton(m_window, glfw_button) == GLFW_PRESS;
}

void InputManager::inject_key_press(i32 glfw_key) {
    switch (glfw_key) {
        case GLFW_KEY_SPACE:
            m_actions.toggle_pause = true;
            break;
        case GLFW_KEY_R:
            m_actions.reset_simulation = true;
            break;
        case GLFW_KEY_T:
            m_actions.toggle_slow_motion = true;
            break;
        case GLFW_KEY_H:
            m_actions.toggle_ui = true;
            break;
        case GLFW_KEY_1: m_actions.scene_switch_index = 0; break;
        case GLFW_KEY_2: m_actions.scene_switch_index = 1; break;
        case GLFW_KEY_3: m_actions.scene_switch_index = 2; break;
        case GLFW_KEY_4: m_actions.scene_switch_index = 3; break;
        case GLFW_KEY_5: m_actions.scene_switch_index = 4; break;
        case GLFW_KEY_6: m_actions.scene_switch_index = 5; break;
        case GLFW_KEY_7: m_actions.scene_switch_index = 6; break;
        default:
            break;
    }
}

void InputManager::inject_pointer_move(f32 x, f32 y) {
    const Vec2 pos{x, y};
    if (m_first_pointer) {
        m_last_pointer = pos;
        m_first_pointer = false;
    }
    m_interaction.pointer_delta += (pos - m_last_pointer);
    m_last_pointer = pos;
    m_interaction.pointer_pos = pos;
}

void InputManager::inject_scroll(f32 dx, f32 dy) {
    m_interaction.scroll_delta += Vec2{dx, dy};
}

} // namespace aqua
