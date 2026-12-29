#pragma once

#include "math/mat.h"
#include "track.h"

#include <vector>

/// Where pillars carry the road, as transformations of a pillar with the size 1. None stands on another road.
std::vector<Mat4f> find_pillars(const Track& track);
