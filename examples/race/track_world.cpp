#include "track_world.h"

#include "pillars.h"
#include "scenery_mesh.h"

#include <algorithm>

namespace {

/// All triangles of a mesh as obstacles.
std::vector<CollisionTriangle> obstacles(const MeshGeometry& geometry, const Mat4f& transform) {
    const auto corner = [&](std::uint32_t index) {
        const Vec3f& p = geometry.positions[index];
        const Vec4f  q = transform.matmul(Vec4f {p[0], p[1], p[2], 1.0f});
        return Vec3f {q[0], q[1], q[2]};
    };
    std::vector<CollisionTriangle> result;
    for (const auto& indices : geometry.slot_indices) {
        for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
            CollisionTriangle triangle;
            triangle.corners   = {corner(indices[i]), corner(indices[i + 1]), corner(indices[i + 2])};
            const Vec3f normal = (triangle.corners[1] - triangle.corners[0]).cross(triangle.corners[2] - triangle.corners[0]).normalised();
            triangle.normals   = {normal, normal, normal};
            triangle.surface   = Surface::Wall;
            result.push_back(triangle);
        }
    }
    return result;
}

}    // namespace

Landscape create_landscape(const Track& track) {
    constexpr float MARGIN = 45.0f;
    Vec2f           low {0.0f, 0.0f};
    Vec2f           high {0.0f, 0.0f};
    for (const PathPoint& point : track.path()) {
        low  = Vec2f {std::min(low[0], point.pose.position[0]), std::min(low[1], point.pose.position[2])};
        high = Vec2f {std::max(high[0], point.pose.position[0]), std::max(high[1], point.pose.position[2])};
    }
    return Landscape((low + high) * 0.5f, (high - low) * 0.5f + MARGIN);
}

CollisionWorld create_collision_world(const Track& track, const Landscape& landscape) {
    CollisionWorld world(landscape);
    for (const PlacedPiece& placed : track.placed_pieces()) {
        world.add(track.piece(placed.kind).collision(), placed.pose);
    }
    const MeshGeometry gate = create_gate();
    for (const Gate& place : track.gates()) {
        world.add(obstacles(gate, place.pose.matrix()), Pose {});
    }
    const MeshGeometry pillar = create_pillar();
    for (const Mat4f& transform : find_pillars(track)) {
        world.add(obstacles(pillar, transform), Pose {});
    }
    return world;
}
