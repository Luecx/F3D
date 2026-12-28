#include "compose_transform.h"

Mat4f compose_transform(const Vec3f& position, const Vec3f& rotation, const Vec3f& scale) {
    constexpr float DEGREES_TO_RADIANS = 3.14159265358979323846f / 180.0f;

    Mat4f           matrix             = Mat4f::eye();
    matrix.translate_3d(position);
    matrix.rotate_3d(rotation[2] * DEGREES_TO_RADIANS, Vec3f {0.0f, 0.0f, 1.0f});
    matrix.rotate_3d(rotation[1] * DEGREES_TO_RADIANS, Vec3f {0.0f, 1.0f, 0.0f});
    matrix.rotate_3d(rotation[0] * DEGREES_TO_RADIANS, Vec3f {1.0f, 0.0f, 0.0f});
    matrix.scale_3d(scale);
    return matrix;
}
