#pragma once

#include "surface.h"

/** @brief One wheel of the car. */
struct WheelState {
    float   compression {0.0f};    ///< How far the spring is pressed in, 0 while the wheel hangs in the air.
    float   steering {0.0f};       ///< Angle to the left in radians.
    float   rotation {0.0f};       ///< Rolling angle in radians.
    bool    grounded {false};
    bool    sliding {false};
    Surface surface {Surface::Road};
};
