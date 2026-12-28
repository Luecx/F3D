#include "frustum.h"

Frustum::Frustum(const Mat4f& view_projection) {
    // A point is inside if -w <= x, y, z <= w in clip space. Each inequality is one plane.
    for (int axis = 0; axis < 3; ++axis) {
        for (int column = 0; column < 4; ++column) {
            planes_[axis * 2][column]     = view_projection(3, column) + view_projection(axis, column);
            planes_[axis * 2 + 1][column] = view_projection(3, column) - view_projection(axis, column);
        }
    }
}

bool Frustum::intersects(const BoundingBox& box) const {
    if (box.empty()) {
        return false;
    }
    for (const Vec4f& plane : planes_) {
        // Test the corner that lies furthest along the plane normal.
        float distance = plane[3];
        for (int axis = 0; axis < 3; ++axis) {
            distance += plane[axis] * (plane[axis] >= 0.0f ? box.max()[axis] : box.min()[axis]);
        }
        if (distance < 0.0f) {
            return false;
        }
    }
    return true;
}
