#pragma once

/** @brief What the driver does. */
struct CarInput {
    float throttle {0.0f};    ///< 0 to 1
    float brake {0.0f};       ///< 0 to 1, drives backwards once the car stands
    float steering {0.0f};    ///< -1 is right, 1 is left
};
