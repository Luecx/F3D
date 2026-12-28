#pragma once

#include "math/mat.h"

/**
 * @brief The shape of the landscape as a function: a river between two wooded slopes.
 *
 * The river runs roughly along the z axis, its water has the height WATER_LEVEL. Everything in the scene asks this
 * class where the ground is.
 */
class RiverValley {
    public:
    static constexpr float WATER_LEVEL = 0.0f;
    static constexpr float EXTENT      = 176.0f;    ///< The landscape reaches from -EXTENT to EXTENT.

    /// Middle of the river.
    float center(float z) const;

    /// Half the width of the river.
    float half_width(float z) const;

    /// Distance to the edge of the river, negative inside of it.
    float shore_distance(float x, float z) const;

    float height(float x, float z) const;
    Vec3f normal(float x, float z) const;

    /// The point on the ground.
    Vec3f ground(float x, float z) const {
        return Vec3f {x, height(x, z), z};
    }
};
