#pragma once

#include "mat.h"

#include <array>

/// View projection matrices of the six faces of a cube map around @p position, in the order and orientation of OpenGL.
std::array<Mat4f, 6> cube_map_views(const Vec3f& position, float near_plane, float far_plane);
