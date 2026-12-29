#pragma once

#include "math/mat.h"

#include <array>

/** @brief Measures of the car in metres, relative to its center of mass. Shared by the physics and the model. */
struct CarShape {
    static constexpr float       WHEEL_RADIUS = 0.36f;
    static constexpr float       TRAVEL       = 0.32f;    ///< Way of a spring from hanging free to its stop.
    static constexpr float       WHEEL_BASE   = 2.75f;

    /// Upper ends of the springs in the order of CarState::wheels.
    static std::array<Vec3f, 4> mounts() {
        constexpr float HEIGHT = 0.10f;
        return {Vec3f {-0.86f, HEIGHT, -1.45f}, Vec3f {0.86f, HEIGHT, -1.45f}, Vec3f {-0.86f, HEIGHT, 1.30f}, Vec3f {0.86f, HEIGHT, 1.30f}};
    }
};
