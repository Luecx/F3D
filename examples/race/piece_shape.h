#pragma once

#include <functional>

/**
 * @brief Describes the center line of a piece and what stands beside it.
 *
 * The angles are in radians and depend on how much of the piece lies behind, 0 to 1.
 */
struct PieceShape {
    using Profile = std::function<float(float)>;

    static Profile constant(float value) {
        return [value](float) { return value; };
    }

    float   length {32.0f};
    Profile yaw   = constant(0.0f);    ///< To the left.
    Profile pitch = constant(0.0f);    ///< Upwards.
    Profile roll  = constant(0.0f);    ///< The right side goes up.
    Profile shift = constant(0.0f);    ///< Moves the road to the right without turning it.

    bool    has_road {true};
    bool    left_wall {false};
    bool    right_wall {false};
    bool    open_start {false};    ///< The road begins here, its end is visible.
    bool    open_end {false};
};
