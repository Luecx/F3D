#include "gate.h"

#include "track_piece.h"

#include <cmath>

bool Gate::passed(const Vec3f& from, const Vec3f& to) const {
    constexpr float HEIGHT = 9.0f;

    const Vec3f     before = pose.to_local(from);
    const Vec3f     after  = pose.to_local(to);
    return before[2] > 0.0f && after[2] <= 0.0f && std::abs(after[0]) < TrackPiece::HALF_WIDTH + 1.5f && after[1] > -1.0f && after[1] < HEIGHT;
}
