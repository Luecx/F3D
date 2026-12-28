#include "bounding_box.h"

#include <algorithm>

void BoundingBox::add(const Vec3f& point) {
    if (empty_) {
        min_   = point;
        max_   = point;
        empty_ = false;
        return;
    }
    for (int axis = 0; axis < 3; ++axis) {
        min_[axis] = std::min(min_[axis], point[axis]);
        max_[axis] = std::max(max_[axis], point[axis]);
    }
}

void BoundingBox::add(const BoundingBox& box) {
    if (!box.empty_) {
        add(box.min_);
        add(box.max_);
    }
}

BoundingBox BoundingBox::transformed(const Mat4f& matrix) const {
    BoundingBox result;
    if (empty_) {
        return result;
    }
    // Every output axis reaches its extreme when each input axis contributes its own extreme.
    Vec3f low;
    Vec3f high;
    for (int row = 0; row < 3; ++row) {
        low[row]  = matrix(row, 3);
        high[row] = matrix(row, 3);
        for (int column = 0; column < 3; ++column) {
            const float a = matrix(row, column) * min_[column];
            const float b = matrix(row, column) * max_[column];
            low[row] += std::min(a, b);
            high[row] += std::max(a, b);
        }
    }
    result.add(low);
    result.add(high);
    return result;
}

float BoundingBox::distance(const Vec3f& point) const {
    Vec3f outside;
    for (int axis = 0; axis < 3; ++axis) {
        outside[axis] = std::max({min_[axis] - point[axis], 0.0f, point[axis] - max_[axis]});
    }
    return outside.length();
}

bool BoundingBox::operator==(const BoundingBox& other) const {
    return empty_ == other.empty_ && min_ == other.min_ && max_ == other.max_;
}
