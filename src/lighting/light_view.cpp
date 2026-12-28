#include "light_view.h"

#include <cmath>

Mat4f light_view(const Vec3f& position, const Vec3f& direction) {
    // Any up vector works unless it is parallel to the direction.
    const bool  vertical = std::abs(direction[1]) > 0.99f;
    const Vec3f up       = vertical ? Vec3f {0.0f, 0.0f, 1.0f} : Vec3f {0.0f, 1.0f, 0.0f};
    return Mat4f().view_look_at(position, position + direction, up);
}
