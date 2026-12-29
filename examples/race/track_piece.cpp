#include "track_piece.h"

#include "piece_shapes.h"
#include "road_builder.h"

#include <algorithm>
#include <cmath>

TrackPiece::TrackPiece(PieceKind kind)
    : kind_(kind)
    , shape_(shape_of(kind)) {
    create_path();
    if (shape_.has_road) {
        create_road();
    }
}

void TrackPiece::create_path() {
    constexpr int STEPS    = 20;    // between two points, for the exact position
    const int     segments = std::max(1, static_cast<int>(std::lround(shape_.length)));
    const float   step     = 1.0f / static_cast<float>(segments * STEPS);

    const auto    right_of = [this](float t) { return Vec3f {std::cos(shape_.yaw(t)), 0.0f, -std::sin(shape_.yaw(t))}; };
    const auto    ahead_of = [this](float t) {
        const float yaw   = shape_.yaw(t);
        const float pitch = shape_.pitch(t);
        return Vec3f {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    };

    Vec3f position {0.0f, 0.0f, 0.0f};
    for (int i = 0; i <= segments; ++i) {
        const float t        = static_cast<float>(i) / static_cast<float>(segments);
        const Vec3f right    = right_of(t);
        const Vec3f up       = right.cross(ahead_of(t));
        const float sideways = (shape_.shift(t + 0.001f) - shape_.shift(t - 0.001f)) / (0.002f * shape_.length);
        const float roll     = shape_.roll(t);
        PathPoint   point;
        point.pose     = Pose::looking(position + right * shape_.shift(t), ahead_of(t) + right * sideways, up * std::cos(roll) - right * std::sin(roll));
        point.distance = shape_.length * t;
        path_.push_back(point);
        for (int j = 0; i < segments && j < STEPS; ++j) {
            position += ahead_of(t + (static_cast<float>(j) + 0.5f) * step) * (step * shape_.length);
        }
    }
    exit_ = Pose::turned(path_.back().pose.position, shape_.yaw(1.0f));
}

void TrackPiece::create_road() {
    RoadBuilder builder(*this);
    builder.build();
    geometry_  = builder.take_geometry();
    collision_ = builder.take_collision();
}
