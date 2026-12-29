#pragma once

#include "math/mat.h"

/** @brief A sphere that is partly inside of something solid. */
struct SphereContact {
    Vec3f normal {0.0f, 1.0f, 0.0f};    ///< Points out of the obstacle.
    float depth {0.0f};
};
