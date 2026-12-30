#pragma once

#include "../math/mat.h"

/** @brief A single flame for the RendererFire. A Fire is one of them, a Burning object has many. */
struct Flame {
    Vec3f position;
    float height {1.0f};
    float radius {0.3f};
    Vec3f lean;
    float speed {1.0f};
    float turbulence {1.0f};
    float intensity {1.0f};
    float foot {1.0f};    ///< Width at the bottom relative to a fire that burns on the ground.
};
