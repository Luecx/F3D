#pragma once

#include "landscape.h"
#include "track.h"

/// Lets the autopilot drive the track in different ways, without a window, and prints the times.
/// Returns false if it does not always reach the finish.
bool check_track(const Track& track, const Landscape& landscape);
