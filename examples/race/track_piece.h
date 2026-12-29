#pragma once

#include "collision_triangle.h"
#include "path_point.h"
#include "piece_kind.h"
#include "piece_shape.h"
#include "resources/mesh_geometry.h"

#include <vector>

/**
 * @brief One building block: center line, geometry and collision. Can be placed any number of times.
 *
 * It starts at the origin and leads along the negative z axis. Slopes and banked curves already start with their
 * angle, so a piece only has to be moved and turned around the vertical axis.
 */
class TrackPiece {
    public:
    static constexpr float HALF_WIDTH = 7.0f;    ///< Of the road including the kerbs.

    explicit TrackPiece(PieceKind kind);

    PieceKind         kind() const {
        return kind_;
    }
    const PieceShape& shape() const {
        return shape_;
    }

    /// From the start to the end, about one per metre.
    const std::vector<PathPoint>& path() const {
        return path_;
    }

    /// Where the next piece has to start: position and direction, without the angles of slopes.
    const Pose& exit() const {
        return exit_;
    }

    /// Slots: Asphalt, Line, Dark, KerbA, KerbB, Boost, Barrier, Accent, Concrete
    const MeshGeometry& geometry() const {
        return geometry_;
    }
    const std::vector<CollisionTriangle>& collision() const {
        return collision_;
    }

    private:
    void                           create_path();
    void                           create_road();

    PieceKind                      kind_;
    PieceShape                     shape_;
    std::vector<PathPoint>         path_;
    Pose                           exit_;
    MeshGeometry                   geometry_;
    std::vector<CollisionTriangle> collision_;
};
