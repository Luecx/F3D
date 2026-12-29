#include "road_builder.h"

#include <cmath>

namespace {

constexpr float EDGE        = TrackPiece::HALF_WIDTH;
constexpr float LINE        = 6.2f;
constexpr float LANE        = 6.0f;
constexpr float BEVEL       = 7.9f;    // the edge falls off slowly, so that a car gets back on the road
constexpr float WALL_BACK   = 7.4f;
constexpr float WALL_HEIGHT = 1.0f;
constexpr float THICKNESS   = 1.0f;
constexpr float BOOST_WIDTH = 6.0f;
constexpr float TILE        = 6.0f;    // size of the asphalt texture

bool            is_gate(PieceKind kind) {
    return kind == PieceKind::Start || kind == PieceKind::Checkpoint || kind == PieceKind::Finish;
}

}    // namespace

void RoadBuilder::build() {
    const std::size_t segments = piece_.path().size() - 1;
    for (std::size_t segment = 0; segment < segments; ++segment) {
        add_segment(segment);
    }
    if (piece_.shape().open_start) {
        add_end(0, false);
    }
    if (piece_.shape().open_end) {
        add_end(segments, true);
    }
}

void RoadBuilder::add_strip(std::size_t segment, const Vec2f& from, const Vec2f& to, const std::string& slot, Surface surface) {
    const PathPoint& start     = piece_.path()[segment];
    const PathPoint& end       = piece_.path()[segment + 1];
    const Vec2f      direction = (to - from).normalised();
    const Vec3f      normal {-direction[1], direction[0], 0.0f};

    const auto       corner = [&](const PathPoint& point, const Vec2f& place) { return point.pose.to_world(Vec3f {place[0], place[1], 0.0f}); };
    const auto       uv     = [&](const PathPoint& point, const Vec2f& place) {
        if (surface == Surface::Boost) {
            return Vec2f {place[0] / BOOST_WIDTH + 0.5f, point.distance / 4.0f};
        }
        return Vec2f {(place[0] + place[1]) / TILE, point.distance / TILE};
    };
    const std::array<Vec3f, 4> corners {corner(start, from), corner(start, to), corner(end, to), corner(end, from)};
    const Vec3f                start_normal = start.pose.direction_to_world(normal);
    const Vec3f                end_normal   = end.pose.direction_to_world(normal);

    mesh_.set_slot(slot);
    const auto a = mesh_.add_vertex(corners[0], start_normal, uv(start, from));
    const auto b = mesh_.add_vertex(corners[1], start_normal, uv(start, to));
    const auto c = mesh_.add_vertex(corners[2], end_normal, uv(end, to));
    const auto d = mesh_.add_vertex(corners[3], end_normal, uv(end, from));
    mesh_.add_quad(a, b, c, d);
    collision_.push_back(CollisionTriangle {{corners[0], corners[1], corners[2]}, {start_normal, start_normal, end_normal}, surface});
    collision_.push_back(CollisionTriangle {{corners[0], corners[2], corners[3]}, {start_normal, end_normal, end_normal}, surface});
}

void RoadBuilder::add_segment(std::size_t segment) {
    const bool        left_wall  = piece_.shape().left_wall;
    const bool        right_wall = piece_.shape().right_wall;
    const std::string kerb       = (segment / 2) % 2 == 0 ? "KerbA" : "KerbB";
    const float       left       = left_wall ? -WALL_BACK : -BEVEL;
    const float       right      = right_wall ? WALL_BACK : BEVEL;

    if (left_wall) {
        add_strip(segment, {-WALL_BACK, -THICKNESS}, {-WALL_BACK, WALL_HEIGHT}, "Barrier", Surface::Wall);
        add_strip(segment, {-WALL_BACK, WALL_HEIGHT}, {-EDGE, WALL_HEIGHT}, "Accent", Surface::Wall);
        add_strip(segment, {-EDGE, WALL_HEIGHT}, {-EDGE, 0.6f}, "Accent", Surface::Wall);
        add_strip(segment, {-EDGE, 0.6f}, {-EDGE, 0.0f}, "Barrier", Surface::Wall);
    } else {
        add_strip(segment, {-BEVEL, -THICKNESS}, {-BEVEL, -0.35f}, "Concrete", Surface::Wall);
        add_strip(segment, {-BEVEL, -0.35f}, {-EDGE, 0.0f}, "Concrete", Surface::Road);
    }
    add_strip(segment, {-EDGE, 0.0f}, {-LINE, 0.0f}, kerb, Surface::Road);
    add_strip(segment, {-LINE, 0.0f}, {-LANE, 0.0f}, "Line", Surface::Road);
    const float width = is_gate(piece_.kind()) ? 1.0f : 3.0f;
    for (float x = -LANE; x < LANE - 0.1f; x += width) {
        add_lane(segment, x, x + width);
    }
    add_strip(segment, {LANE, 0.0f}, {LINE, 0.0f}, "Line", Surface::Road);
    add_strip(segment, {LINE, 0.0f}, {EDGE, 0.0f}, kerb, Surface::Road);
    if (right_wall) {
        add_strip(segment, {EDGE, 0.0f}, {EDGE, 0.6f}, "Barrier", Surface::Wall);
        add_strip(segment, {EDGE, 0.6f}, {EDGE, WALL_HEIGHT}, "Accent", Surface::Wall);
        add_strip(segment, {EDGE, WALL_HEIGHT}, {WALL_BACK, WALL_HEIGHT}, "Accent", Surface::Wall);
        add_strip(segment, {WALL_BACK, WALL_HEIGHT}, {WALL_BACK, -THICKNESS}, "Barrier", Surface::Wall);
    } else {
        add_strip(segment, {EDGE, 0.0f}, {BEVEL, -0.35f}, "Concrete", Surface::Road);
        add_strip(segment, {BEVEL, -0.35f}, {BEVEL, -THICKNESS}, "Concrete", Surface::Wall);
    }
    add_strip(segment, {right, -THICKNESS}, {left, -THICKNESS}, "Concrete", Surface::Wall);
}

void RoadBuilder::add_lane(std::size_t segment, float left, float right) {
    std::string slot    = "Asphalt";
    Surface     surface = Surface::Road;
    const auto  column  = static_cast<int>(std::floor(left + LANE + 0.5f));
    const auto  row     = static_cast<int>(segment);
    switch (piece_.kind()) {
        case PieceKind::Boost:
            if (std::abs(left + right) < BOOST_WIDTH && segment >= 6 && segment < 26) {
                slot    = "Boost";
                surface = Surface::Boost;
            }
            break;
        case PieceKind::Finish:
            if (row >= 14 && row < 18) {
                slot = (row + column) % 2 == 0 ? "Line" : "Dark";
            }
            break;
        case PieceKind::Start:
            slot = row == 16 ? "Line" : slot;
            break;
        case PieceKind::Checkpoint:
            slot = row == 16 && column % 2 == 0 ? "Line" : slot;
            break;
        default: break;
    }
    add_strip(segment, {left, 0.0f}, {right, 0.0f}, slot, surface);
}

void RoadBuilder::add_end(std::size_t point, bool faces_forward) {
    const Pose&          pose   = piece_.path()[point].pose;
    const Vec3f          normal = faces_forward ? pose.forward() : -pose.forward();
    std::array<Vec3f, 4> corners {pose.to_world({-BEVEL, -THICKNESS, 0.0f}), pose.to_world({BEVEL, -THICKNESS, 0.0f}), pose.to_world({EDGE, 0.0f, 0.0f}), pose.to_world({-EDGE, 0.0f, 0.0f})};
    if (faces_forward) {
        std::swap(corners[0], corners[1]);
        std::swap(corners[2], corners[3]);
    }
    add_quad(corners, normal, "Concrete");

    if (piece_.kind() == PieceKind::Runout) {
        const auto  corner = [&](float x, float y, float z) { return pose.to_world(Vec3f {x, y, z}); };
        const float back   = 0.4f;
        add_quad({corner(-WALL_BACK, 0.0f, 0.0f), corner(WALL_BACK, 0.0f, 0.0f), corner(WALL_BACK, 1.4f, 0.0f), corner(-WALL_BACK, 1.4f, 0.0f)}, -pose.forward(), "Accent");
        add_quad({corner(-WALL_BACK, 1.4f, 0.0f), corner(WALL_BACK, 1.4f, 0.0f), corner(WALL_BACK, 1.4f, -back), corner(-WALL_BACK, 1.4f, -back)}, pose.up(), "Barrier");
        add_quad({corner(WALL_BACK, -THICKNESS, -back), corner(-WALL_BACK, -THICKNESS, -back), corner(-WALL_BACK, 1.4f, -back), corner(WALL_BACK, 1.4f, -back)}, pose.forward(), "Barrier");
        add_quad({corner(WALL_BACK, -THICKNESS, 0.0f), corner(WALL_BACK, -THICKNESS, -back), corner(WALL_BACK, 1.4f, -back), corner(WALL_BACK, 1.4f, 0.0f)}, pose.right(), "Barrier");
        add_quad({corner(-WALL_BACK, -THICKNESS, -back), corner(-WALL_BACK, -THICKNESS, 0.0f), corner(-WALL_BACK, 1.4f, 0.0f), corner(-WALL_BACK, 1.4f, -back)}, -pose.right(), "Barrier");
    }
}

void RoadBuilder::add_quad(const std::array<Vec3f, 4>& corners, const Vec3f& normal, const std::string& slot) {
    mesh_.set_slot(slot);
    std::array<std::uint32_t, 4> vertices {};
    for (std::size_t i = 0; i < 4; ++i) {
        vertices[i] = mesh_.add_vertex(corners[i], normal, Vec2f {corners[i][0] / TILE, corners[i][1] / TILE});
    }
    mesh_.add_quad(vertices[0], vertices[1], vertices[2], vertices[3]);
    collision_.push_back(CollisionTriangle {{corners[0], corners[1], corners[2]}, {normal, normal, normal}, Surface::Wall});
    collision_.push_back(CollisionTriangle {{corners[0], corners[2], corners[3]}, {normal, normal, normal}, Surface::Wall});
}
