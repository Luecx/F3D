#pragma once

#include "mat.h"

/// Builds a matrix that scales first, then rotates (Euler angles in degrees, order x, y, z) and moves last.
Mat4f compose_transform(const Vec3f& position, const Vec3f& rotation, const Vec3f& scale);
