#pragma once

#include "core/types.hpp"

struct GLFWwindow;

namespace aqua {

enum class InteractionMode {
    OrbitCamera,
    Drag,
    Throw,
    Wave,
    Vortex,
    Push
};

struct InteractionState {
    InteractionMode mode{InteractionMode::OrbitCamera};
    bool pointer_active{false};
    Vec2 pointer_pos{0.0f};
    Vec2 pointer_delta{0.0f};
    Vec2 scroll_delta{0.0f};
    f32 brush_radius{0.35f};
    f32 force_strength{18.0f};
};

struct InputActions {
    bool toggle_pause{false};
    bool reset_simulation{false};
    bool toggle_slow_motion{false};
    bool toggle_ui{false};
    i32 scene_switch_index{-1}; // 0..6 when a number key 1..7 is pressed
    i32 camera_preset_index{-1};
};

class InputManager {
public:
    InputManager() = default;

    void attach_window(GLFWwindow* window);
    void poll();
    void clear_frame_deltas();

    void set_interaction_mode(InteractionMode mode) noexcept { m_interaction.mode = mode; }
    [[nodiscard]] InteractionMode interaction_mode() const noexcept { return m_interaction.mode; }

    [[nodiscard]] const InteractionState& interaction() const noexcept { return m_interaction; }
    [[nodiscard]] const InputActions& actions() const noexcept { return m_actions; }

    [[nodiscard]] bool is_key_down(i32 glfw_key) const;
    [[nodiscard]] bool is_mouse_button_down(i32 glfw_button) const;

    // Headless / test injection helpers
    void inject_key_press(i32 glfw_key);
    void inject_pointer_move(f32 x, f32 y);
    void inject_scroll(f32 dx, f32 dy);

private:
    GLFWwindow* m_window{nullptr};
    InteractionState m_interaction{};
    InputActions m_actions{};
    bool m_first_pointer{true};
    Vec2 m_last_pointer{0.0f};
};

} // namespace aqua
