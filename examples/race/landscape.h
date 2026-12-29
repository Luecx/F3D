#pragma once

#include "math/mat.h"

/** @brief Shape of the ground: a flat meadow for the track with hills around it. */
class Landscape {
    public:
    /// @param center,half_size The rectangle in the plane that stays flat.
    Landscape(const Vec2f& center, const Vec2f& half_size)
        : center_(center)
        , half_size_(half_size) {}

    float        height(float x, float z) const;
    Vec3f        normal(float x, float z) const;

    /// Distance to the flat rectangle, 0 inside.
    float        distance(float x, float z) const;

    const Vec2f& center() const {
        return center_;
    }
    const Vec2f& half_size() const {
        return half_size_;
    }

    private:
    Vec2f center_;
    Vec2f half_size_;
};
