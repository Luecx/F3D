#pragma once

#include "bounding_box.h"
#include "mat.h"

#include <array>

/** @brief The volume seen by a camera or light, used to skip what is outside. */
class Frustum {
    public:
    explicit Frustum(const Mat4f& view_projection);

    /// False only if the box is certainly outside. Boxes close to an edge may be reported as inside.
    bool intersects(const BoundingBox& box) const;

    private:
    std::array<Vec4f, 6> planes_;
};
