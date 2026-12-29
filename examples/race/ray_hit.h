#pragma once

#include "math/mat.h"
#include "surface.h"

/** @brief The point where a ray meets the track or the ground. */
struct RayHit {
    float   distance {0.0f};
    Vec3f   normal {0.0f, 1.0f, 0.0f};
    Surface surface {Surface::Grass};
};
