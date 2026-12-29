#pragma once

#include "gate.h"
#include "path_point.h"
#include "piece_kind.h"
#include "placed_piece.h"
#include "track_piece.h"

#include <cstddef>
#include <map>
#include <vector>

/** @brief A sequence of building blocks from the start to the finish. */
class Track {
    public:
    /// Puts each piece at the end of the one before. The first one starts at the origin.
    explicit Track(const std::vector<PieceKind>& layout);

    const std::vector<PlacedPiece>& placed_pieces() const {
        return placed_;
    }
    const TrackPiece& piece(PieceKind kind) const {
        return pieces_.at(kind);
    }

    /// Every kind that is used, once.
    const std::map<PieceKind, TrackPiece>& pieces() const {
        return pieces_;
    }

    /// The center line of the whole track.
    const std::vector<PathPoint>& path() const {
        return path_;
    }
    float length() const {
        return path_.back().distance;
    }

    /// The first one is the start, the last one the finish.
    const std::vector<Gate>& gates() const {
        return gates_;
    }

    /// Distance in the plane from a place to the closest point of the center line.
    float distance_to(float x, float z) const;

    private:
    std::map<PieceKind, TrackPiece> pieces_;
    std::vector<PlacedPiece>        placed_;
    std::vector<PathPoint>          path_;
    std::vector<Gate>               gates_;
};
