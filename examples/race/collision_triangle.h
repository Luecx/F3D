#pragma once

#include "math/mat.h"
#include "surface.h"

#include <array>

/** @brief Triangle that the car can touch. Its front is where the corners are counterclockwise. */
struct CollisionTriangle {
    std::array<Vec3f, 3> corners;
    std::array<Vec3f, 3> normals;    ///< Per corner, so that a car drives smoothly over the edges of a curved road.
    Surface              surface {Surface::Road};
};
