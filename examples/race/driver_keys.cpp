#include "driver_keys.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>

void DriverKeys::update() {
    const auto any = [this](std::initializer_list<int> keys) { return std::any_of(keys.begin(), keys.end(), [this](int key) { return glfwGetKey(window_, key) == GLFW_PRESS; }); };

    input_.throttle              = any({GLFW_KEY_UP, GLFW_KEY_W}) ? 1.0f : 0.0f;
    input_.brake                 = any({GLFW_KEY_DOWN, GLFW_KEY_S, GLFW_KEY_SPACE}) ? 1.0f : 0.0f;
    input_.steering              = (any({GLFW_KEY_LEFT, GLFW_KEY_A}) ? 1.0f : 0.0f) - (any({GLFW_KEY_RIGHT, GLFW_KEY_D}) ? 1.0f : 0.0f);
    std::array<bool, 3> pressed {any({GLFW_KEY_R, GLFW_KEY_BACKSPACE, GLFW_KEY_DELETE}), any({GLFW_KEY_ENTER, GLFW_KEY_KP_ENTER}), any({GLFW_KEY_C})};

    GLFWgamepadstate    pad;
    if (glfwJoystickIsGamepad(GLFW_JOYSTICK_1) && glfwGetGamepadState(GLFW_JOYSTICK_1, &pad)) {
        const auto  trigger = [&](int axis) { return std::clamp(pad.axes[axis] * 0.5f + 0.5f, 0.0f, 1.0f); };
        const float stick   = pad.axes[GLFW_GAMEPAD_AXIS_LEFT_X];
        input_.throttle     = std::max({input_.throttle, trigger(GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER), pad.buttons[GLFW_GAMEPAD_BUTTON_A] ? 1.0f : 0.0f});
        input_.brake        = std::max({input_.brake, trigger(GLFW_GAMEPAD_AXIS_LEFT_TRIGGER) > 0.05f ? trigger(GLFW_GAMEPAD_AXIS_LEFT_TRIGGER) : 0.0f, pad.buttons[GLFW_GAMEPAD_BUTTON_X] ? 1.0f : 0.0f});
        input_.steering     = std::clamp(input_.steering - (std::abs(stick) > 0.12f ? stick : 0.0f), -1.0f, 1.0f);
        pressed[0]          = pressed[0] || pad.buttons[GLFW_GAMEPAD_BUTTON_BACK];
        pressed[1]          = pressed[1] || pad.buttons[GLFW_GAMEPAD_BUTTON_B];
        pressed[2]          = pressed[2] || pad.buttons[GLFW_GAMEPAD_BUTTON_Y];
    }
    for (std::size_t i = 0; i < pressed.size(); ++i) {
        started_[i] = pressed[i] && !pressed_[i];
    }
    pressed_ = pressed;
}
