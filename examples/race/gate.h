#pragma once

#include "piece_kind.h"
#include "pose.h"

/** @brief Start, checkpoint or finish. The car has to drive through it. */
struct Gate {
    PieceKind kind {PieceKind::Checkpoint};
    Pose      pose;                  ///< On the road in the middle of the gate.
    float     distance {0.0f};       ///< Along the track.

    /// True if something that moves between the two points passes the gate in the driving direction.
    bool      passed(const Vec3f& from, const Vec3f& to) const;
};
