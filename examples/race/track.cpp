#include "track.h"

#include <algorithm>
#include <cmath>
#include <limits>

Track::Track(const std::vector<PieceKind>& layout) {
    constexpr float ROAD_HEIGHT = 0.25f;    // the lower part of the road is in the ground

    Pose            pose = Pose::turned(Vec3f {0.0f, ROAD_HEIGHT, 0.0f}, 0.0f);
    float           distance = 0.0f;
    for (const PieceKind kind : layout) {
        const TrackPiece& piece = pieces_.try_emplace(kind, kind).first->second;
        placed_.push_back(PlacedPiece {kind, pose});
        if (kind == PieceKind::Start || kind == PieceKind::Checkpoint || kind == PieceKind::Finish) {
            const PathPoint& middle = piece.path()[piece.path().size() / 2];
            gates_.push_back(Gate {kind, pose.combined(middle.pose), distance + middle.distance});
        }
        // The last point of a piece is the first one of the next.
        for (std::size_t i = path_.empty() ? 0 : 1; i < piece.path().size(); ++i) {
            path_.push_back(PathPoint {pose.combined(piece.path()[i].pose), distance + piece.path()[i].distance});
        }
        distance += piece.shape().length;
        pose = pose.combined(piece.exit());
    }
}

float Track::distance_to(float x, float z) const {
    float closest = std::numeric_limits<float>::infinity();
    for (const PathPoint& point : path_) {
        closest = std::min(closest, std::hypot(point.pose.position[0] - x, point.pose.position[2] - z));
    }
    return closest;
}
