#pragma once

#include "car_input.h"

#include <array>

struct GLFWwindow;

/** @brief Keyboard and gamepad of the player. */
class DriverKeys {
    public:
    explicit DriverKeys(GLFWwindow* window)
        : window_(window) {}

    /// Reads all keys. Called once per frame, the functions below give the result.
    void            update();

    const CarInput& input() const {
        return input_;
    }

    // True in the frame in which the key was pressed
    bool restart() const {
        return started_[0];
    }
    bool respawn() const {
        return started_[1];
    }
    bool switch_camera() const {
        return started_[2];
    }

    private:
    GLFWwindow*         window_;
    CarInput            input_;
    std::array<bool, 3> pressed_ {};
    std::array<bool, 3> started_ {};
};
