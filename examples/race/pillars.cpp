#include "pillars.h"

#include "math/compose_transform.h"

#include <algorithm>
#include <cmath>

namespace {

bool is_free(const Track& track, const Vec3f& top) {
    constexpr float NEEDED = TrackPiece::HALF_WIDTH + 2.5f;
    return std::none_of(track.path().begin(), track.path().end(), [&](const PathPoint& point) {
        const Vec3f& position = point.pose.position;
        return position[1] < top[1] - 2.0f && std::hypot(position[0] - top[0], position[2] - top[2]) < NEEDED;
    });
}

}    // namespace

std::vector<Mat4f> find_pillars(const Track& track) {
    constexpr float     SPACING    = 14.0f;
    constexpr float     THICKNESS  = 0.95f;
    constexpr float     MIN_HEIGHT = 2.2f;

    std::vector<Mat4f>  result;
    for (const PlacedPiece& placed : track.placed_pieces()) {
        const TrackPiece& piece = track.piece(placed.kind);
        if (!piece.shape().has_road) {
            continue;
        }
        const bool  loop = placed.kind == PieceKind::Loop;
        float       next = SPACING / 2.0f;
        for (const PathPoint& point : piece.path()) {
            if (point.distance < next) {
                continue;
            }
            next += loop ? 5.0f : SPACING;
            const Pose pose = placed.pose.combined(point.pose);
            if (pose.up()[1] < (loop ? -0.75f : 0.6f)) {
                continue;
            }
            for (const float side : {-4.6f, 4.6f}) {
                const Vec3f top = pose.to_world(Vec3f {side, loop ? -THICKNESS - 0.5f : -THICKNESS, 0.0f});
                if (top[1] > MIN_HEIGHT && is_free(track, top)) {
                    result.push_back(compose_transform(Vec3f {top[0], -0.5f, top[2]}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.9f, top[1] + 0.6f, 0.9f}));
                }
            }
        }
    }
    return result;
}
