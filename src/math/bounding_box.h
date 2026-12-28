#pragma once

#include "mat.h"

/** @brief Axis-aligned box. A new box is empty until something is added to it. */
class BoundingBox {
    public:
    void add(const Vec3f& point);
    void add(const BoundingBox& box);

    /// The box around this box after applying @p matrix.
    BoundingBox transformed(const Mat4f& matrix) const;

    /// Distance to the closest point of the box, 0 inside of it.
    float distance(const Vec3f& point) const;

    bool  empty() const {
        return empty_;
    }
    const Vec3f& min() const {
        return min_;
    }
    const Vec3f& max() const {
        return max_;
    }

    bool operator==(const BoundingBox& other) const;
    bool operator!=(const BoundingBox& other) const {
        return !(*this == other);
    }

    private:
    Vec3f min_ {0.0f, 0.0f, 0.0f};
    Vec3f max_ {0.0f, 0.0f, 0.0f};
    bool  empty_ {true};
};
