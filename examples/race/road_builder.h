#pragma once

#include "collision_triangle.h"
#include "mesh_builder.h"
#include "track_piece.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

/** @brief Pulls the cross section of the road along the center line of a piece. */
class RoadBuilder {
    public:
    explicit RoadBuilder(const TrackPiece& piece)
        : piece_(piece) {}

    void         build();

    MeshGeometry take_geometry() {
        return mesh_.finish();
    }
    std::vector<CollisionTriangle> take_collision() {
        return std::move(collision_);
    }

    private:
    /// Adds the area between two points of the cross section, seen in the driving direction from left to right.
    void add_strip(std::size_t segment, const Vec2f& from, const Vec2f& to, const std::string& slot, Surface surface);
    void add_segment(std::size_t segment);
    void add_lane(std::size_t segment, float left, float right);

    /// Closes the road at its first or last point.
    void                           add_end(std::size_t point, bool faces_forward);
    void                           add_quad(const std::array<Vec3f, 4>& corners, const Vec3f& normal, const std::string& slot);

    const TrackPiece&              piece_;
    MeshBuilder                    mesh_;
    std::vector<CollisionTriangle> collision_;
};
