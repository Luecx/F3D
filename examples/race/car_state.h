#pragma once

#include "pose.h"
#include "wheel_state.h"

#include <array>

/** @brief Everything that changes while the car drives. */
struct CarState {
    Pose                      pose;    ///< Of the center of mass.
    Vec3f                     velocity {0.0f, 0.0f, 0.0f};
    Vec3f                     angular_velocity {0.0f, 0.0f, 0.0f};    ///< In world space, radians per second.
    std::array<WheelState, 4> wheels;                                 ///< Front left, front right, rear left, rear right.
    float                     steering {0.0f};                        ///< Follows the input with a short delay.
    float                     boost_time {0.0f};                      ///< Seconds until the boost ends.

    /// Along the car, negative backwards.
    float speed() const {
        return velocity.dot(pose.forward());
    }
    int grounded_wheels() const {
        int count = 0;
        for (const WheelState& wheel : wheels) {
            count += wheel.grounded ? 1 : 0;
        }
        return count;
    }
};
