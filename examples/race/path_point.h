#pragma once

#include "pose.h"

/** @brief A point on the center line of the road. */
struct PathPoint {
    Pose  pose;               ///< Looks along the road, up is away from its surface.
    float distance {0.0f};    ///< Length of the road up to here.
};
