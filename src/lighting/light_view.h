#pragma once

#include "../math/mat.h"

/// View matrix of a light that shines from @p position along @p direction.
Mat4f light_view(const Vec3f& position, const Vec3f& direction);
