#include "cube_map_views.h"

#include <cstddef>

std::array<Mat4f, 6> cube_map_views(const Vec3f& position, float near_plane, float far_plane) {
    static const Vec3f   DIRECTIONS[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    static const Vec3f   UP_VECTORS[] = {{0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, -1, 0}};

    const Mat4f          projection   = Mat4f().view_perspective(90.0f, 1.0f, near_plane, far_plane);
    std::array<Mat4f, 6> views;
    for (std::size_t face = 0; face < views.size(); ++face) {
        views[face] = projection.matmul(Mat4f().view_look_at(position, position + DIRECTIONS[face], UP_VECTORS[face]));
    }
    return views;
}
