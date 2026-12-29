#pragma once

#include "piece_kind.h"
#include "pose.h"

/** @brief A building block at its place in the track. */
struct PlacedPiece {
    PieceKind kind;
    Pose      pose;
};
