#pragma once

#include "collision_world.h"
#include "landscape.h"
#include "track.h"

/// A meadow that is large enough for the track.
Landscape      create_landscape(const Track& track);

/// Everything the car can touch.
CollisionWorld create_collision_world(const Track& track, const Landscape& landscape);
