#include "block_shapes.h"

#include "mesh_builder.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace {

constexpr float PI          = 3.14159265f;
constexpr float EDGE_RADIUS = 0.05f;
constexpr int   EDGE_STEPS  = 4;

/// A corner of the outline with the directions the surface faces before and after it.
struct OutlinePoint {
    Vec2f position;
    Vec2f normal_before;
    Vec2f normal_after;
    float along;    ///< Length of the outline up to here.
};

/// One line around the shape. Together they form the round edges at both ends.
struct Ring {
    float z;
    float inset;
    float normal_z;
};

float cross(const Vec2f& a, const Vec2f& b) {
    return a[0] * b[1] - a[1] * b[0];
}

/// Rounds the outer corners of a counterclockwise polygon. Slight bends become smooth, inner corners stay sharp.
std::vector<OutlinePoint> round_corners(const std::vector<Vec2f>& polygon) {
    constexpr float           SMOOTH = 0.9f;
    std::vector<OutlinePoint> outline;
    float                     along = 0.0f;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2f& corner = polygon[i];
        const Vec2f  before = (corner - polygon[(i + polygon.size() - 1) % polygon.size()]).normalised();
        const Vec2f  next   = polygon[(i + 1) % polygon.size()] - corner;
        const Vec2f  after  = next.normalised();
        const Vec2f  normal_before {before[1], -before[0]};
        const Vec2f  normal_after {after[1], -after[0]};
        if (before.dot(after) > SMOOTH) {
            const Vec2f normal = (normal_before + normal_after).normalised();
            outline.push_back({corner, normal, normal, along});
        } else if (cross(before, after) < 0.0f) {
            outline.push_back({corner, normal_before, normal_after, along});
        } else {
            const float angle  = std::acos(before.dot(after));
            const float reach  = EDGE_RADIUS * std::tan(angle / 2);
            const Vec2f center = corner - before * reach - normal_before * EDGE_RADIUS;
            for (int step = 0; step <= EDGE_STEPS; ++step) {
                const float t = static_cast<float>(step) / EDGE_STEPS;
                const Vec2f normal = normal_before * std::cos(angle * t) + before * std::sin(angle * t);
                outline.push_back({center + normal * EDGE_RADIUS, normal, normal, along + reach * (2.0f * t - 1.0f)});
            }
        }
        along += next.length();
    }
    // Back at the start, but at the end of the texture
    OutlinePoint last = outline.front();
    last.along += along;
    outline.push_back(last);
    return outline;
}

/// The point of the outline moved inwards, so that both neighbouring sides move by @p inset.
Vec2f moved_inwards(const OutlinePoint& point, float inset) {
    return point.position - (point.normal_before + point.normal_after) * (inset / (1.0f + point.normal_before.dot(point.normal_after)));
}

/// Fills a counterclockwise polygon by cutting off one corner after the other.
void add_polygon(MeshBuilder& builder, const std::vector<Vec2f>& polygon, float z, bool front) {
    const Vec3f                normal {0.0f, 0.0f, front ? 1.0f : -1.0f};
    std::vector<std::uint32_t> vertices;
    std::vector<std::size_t>   rest;
    for (const Vec2f& point : polygon) {
        rest.push_back(vertices.size());
        vertices.push_back(builder.add_vertex(Vec3f {point[0], point[1], z}, normal, point));
    }
    const auto is_ear = [&](std::size_t a, std::size_t b, std::size_t c) {
        if (cross(polygon[b] - polygon[a], polygon[c] - polygon[b]) <= 0.0f) {
            return false;
        }
        for (const std::size_t i : rest) {
            const Vec2f& p = polygon[i];
            if (i != a && i != b && i != c && cross(polygon[b] - polygon[a], p - polygon[a]) >= 0.0f && cross(polygon[c] - polygon[b], p - polygon[b]) >= 0.0f
                && cross(polygon[a] - polygon[c], p - polygon[c]) >= 0.0f) {
                return false;
            }
        }
        return true;
    };
    while (rest.size() >= 3) {
        std::size_t ear = 0;
        while (ear < rest.size() && !is_ear(rest[(ear + rest.size() - 1) % rest.size()], rest[ear], rest[(ear + 1) % rest.size()])) {
            ++ear;
        }
        if (ear == rest.size()) {
            break;    // only corners without an area are left
        }
        const auto a = vertices[rest[(ear + rest.size() - 1) % rest.size()]];
        const auto b = vertices[rest[ear]];
        const auto c = vertices[rest[(ear + 1) % rest.size()]];
        builder.add_triangle(a, front ? b : c, front ? c : b);
        rest.erase(rest.begin() + static_cast<std::ptrdiff_t>(ear));
    }
}

/// Extends a counterclockwise polygon from z = 0 to @p width and rounds all outer edges.
/// @param uv_start Moves the texture along the outline.
MeshGeometry extrude(const std::vector<Vec2f>& polygon, float width, float uv_start = 0.0f) {
    const auto        outline = round_corners(polygon);
    std::vector<Ring> rings;
    for (int step = EDGE_STEPS; step >= -EDGE_STEPS; --step) {
        const float angle = PI / 2 * static_cast<float>(step) / EDGE_STEPS;
        const float inset = EDGE_RADIUS * (1.0f - std::cos(angle));
        const float edge  = EDGE_RADIUS * (1.0f - std::abs(std::sin(angle)));
        if (step >= 0) {
            rings.push_back({width - edge, inset, std::sin(angle)});
        }
        if (step <= 0) {
            rings.push_back({edge, inset, std::sin(angle)});
        }
    }

    MeshBuilder builder;
    builder.set_slot("Block");
    const auto add_vertex = [&](const OutlinePoint& point, const Vec2f& normal, const Ring& ring) {
        const Vec2f position = moved_inwards(point, ring.inset);
        const float flat     = std::sqrt(1.0f - ring.normal_z * ring.normal_z);
        return builder.add_vertex(Vec3f {position[0], position[1], ring.z}, Vec3f {normal[0] * flat, normal[1] * flat, ring.normal_z}, Vec2f {uv_start + point.along, ring.z});
    };
    for (std::size_t i = 0; i + 1 < outline.size(); ++i) {
        for (std::size_t j = 0; j + 1 < rings.size(); ++j) {
            const auto a = add_vertex(outline[i], outline[i].normal_after, rings[j]);
            const auto b = add_vertex(outline[i], outline[i].normal_after, rings[j + 1]);
            const auto c = add_vertex(outline[i + 1], outline[i + 1].normal_before, rings[j + 1]);
            const auto d = add_vertex(outline[i + 1], outline[i + 1].normal_before, rings[j]);
            builder.add_quad(a, b, c, d);
        }
    }

    // Moved inwards by the whole radius, all points of a round corner are the same one.
    std::vector<Vec2f> end;
    for (std::size_t i = 0; i + 1 < outline.size(); ++i) {
        const Vec2f point = moved_inwards(outline[i], EDGE_RADIUS);
        if (end.empty() || (point - end.back()).length() > 1e-4f) {
            end.push_back(point);
        }
    }
    add_polygon(builder, end, width, true);
    add_polygon(builder, end, 0.0f, false);
    return builder.finish();
}

/// Slope of light, irregular bumps in space: waves in different directions on top of each other.
Vec3f bump_slope(const Vec3f& position) {
    constexpr int   WAVES = 12;
    constexpr float SLOPE = 0.016f;
    Vec3f           slope {0.0f, 0.0f, 0.0f};
    for (int i = 0; i < WAVES; ++i) {
        // Directions that are spread evenly over a ball
        const float number     = static_cast<float>(i);
        const float height     = 1.0f - (2.0f * number + 1.0f) / WAVES;
        const float around     = 2.39996f * number;
        const float flat       = std::sqrt(1.0f - height * height);
        const Vec3f direction {flat * std::cos(around), height, flat * std::sin(around)};
        const float wavelength = 0.45f + 0.06f * static_cast<float>(i * 5 % WAVES);
        slope += direction * (SLOPE * std::cos(2.0f * PI / wavelength * direction.dot(position) + 1.7f * number));
    }
    return slope;
}

}    // namespace

MeshGeometry create_block(const Vec3f& size) {
    return extrude({{0.0f, 0.0f}, {size[0], 0.0f}, {size[0], size[1]}, {0.0f, size[1]}}, size[2]);
}

MeshGeometry create_ramp(float length, float rise, float width, float base) {
    return extrude({{0.0f, 0.0f}, {length, 0.0f}, {length, base + rise}, {0.0f, base}}, width);
}

MeshGeometry create_stairs(int steps, float step_size, float width, float base) {
    std::vector<Vec2f> polygon {{0.0f, 0.0f}, {step_size * static_cast<float>(steps), 0.0f}};
    for (int i = steps; i > 0; --i) {
        const float top = base + step_size * static_cast<float>(i);
        polygon.push_back({step_size * static_cast<float>(i), top});
        polygon.push_back({step_size * static_cast<float>(i - 1), top});
    }
    return extrude(polygon, width, step_size / 2);    // one line in the middle of each step
}

MeshGeometry create_arch(const Vec3f& size, float side) {
    constexpr int   SEGMENTS = 32;
    constexpr float TOP      = 1.0f;    // height above the opening
    const float     radius   = size[0] / 2 - side;
    const float     feet     = size[1] - TOP - radius;

    std::vector<Vec2f> polygon {{size[0] - side, 0.0f}, {size[0], 0.0f}, {size[0], size[1]}, {0.0f, size[1]}, {0.0f, 0.0f}, {side, 0.0f}};
    for (int i = 0; i <= SEGMENTS; ++i) {
        const float angle = PI * static_cast<float>(i) / SEGMENTS;
        polygon.push_back({size[0] / 2 - radius * std::cos(angle), feet + radius * std::sin(angle)});
    }
    return extrude(polygon, size[2]);
}

MeshGeometry create_column(float height) {
    constexpr int      SIDES         = 48;
    constexpr float    CIRCUMFERENCE = 4.0f;    // whole meters, so that the lines meet
    const float        radius        = CIRCUMFERENCE / (2.0f * SIDES * std::sin(PI / SIDES));
    std::vector<Vec2f> polygon;
    for (int i = 0; i < SIDES; ++i) {
        const float angle = 2.0f * PI * static_cast<float>(i) / SIDES;
        polygon.push_back({radius * std::cos(angle), radius * std::sin(angle)});
    }
    return extrude(polygon, height);
}

MeshGeometry create_nozzle(float length, float radius) {
    constexpr int   SIDES     = 48;
    constexpr int   STEPS     = 12;
    constexpr float THICKNESS = 0.03f;
    constexpr float THROAT    = 0.45f;    // relative to the opening

    // Outside from the throat to the opening, then inside back again. x is the distance to the axis.
    std::vector<Vec2f> profile;
    for (int i = 0; i <= STEPS; ++i) {
        const float t = static_cast<float>(i) / STEPS;
        profile.push_back({radius * (THROAT + (1.0f - THROAT) * std::sqrt(t)), length * (t - 1.0f)});
    }
    for (int i = STEPS; i >= 0; --i) {
        profile.push_back({profile[static_cast<std::size_t>(i)][0] - THICKNESS, profile[static_cast<std::size_t>(i)][1]});
    }

    MeshBuilder builder;
    builder.set_slot("Block");
    float along = 0.0f;
    for (std::size_t i = 0; i + 1 < profile.size(); ++i) {
        const Vec2f                step = profile[i + 1] - profile[i];
        const Vec2f                normal = Vec2f {step[1], -step[0]}.normalised();
        std::vector<std::uint32_t> vertices;
        for (int side = 0; side <= SIDES; ++side) {
            const float turn  = static_cast<float>(side) / SIDES;
            const float x     = std::cos(2.0f * PI * turn);
            const float y     = std::sin(2.0f * PI * turn);
            for (const Vec2f& point : {profile[i], profile[i + 1]}) {
                const float v = &point == &profile[i] ? along : along + step.length();
                vertices.push_back(builder.add_vertex(Vec3f {x * point[0], y * point[0], point[1]}, Vec3f {x * normal[0], y * normal[0], normal[1]}, Vec2f {4.0f * turn, v}));
            }
        }
        for (std::size_t side = 0; side < SIDES; ++side) {
            builder.add_quad(vertices[2 * side], vertices[2 * side + 2], vertices[2 * side + 3], vertices[2 * side + 1]);
        }
        along += step.length();
    }
    return builder.finish();
}

MeshGeometry create_body(const Vec3f& size) {
    constexpr int   STEPS = 96;      // per side of the cube
    constexpr float POWER = 3.4f;    // 2 is a ball, larger numbers come closer to a cube
    const auto      power = [](float x, float exponent) { return std::copysign(std::pow(std::abs(x), exponent), x); };

    MeshBuilder builder;
    builder.set_slot("Block");
    for (int side = 0; side < 6; ++side) {
        const int   axis = side / 2;
        const float sign = side % 2 == 0 ? 1.0f : -1.0f;
        const int   u    = (axis + 1) % 3;
        const int   v    = (axis + 2) % 3;
        std::vector<std::uint32_t> vertices;
        for (int i = 0; i <= STEPS; ++i) {
            for (int j = 0; j <= STEPS; ++j) {
                // Even steps of the angle, so that the vertices do not crowd in the corners
                Vec3f cube;
                cube[axis] = sign;
                cube[u]    = std::tan((static_cast<float>(i) / STEPS - 0.5f) * PI / 2) * sign;
                cube[v]    = std::tan((static_cast<float>(j) / STEPS - 0.5f) * PI / 2);
                const float length = std::pow(std::pow(std::abs(cube[0]), POWER) + std::pow(std::abs(cube[1]), POWER) + std::pow(std::abs(cube[2]), POWER), 1.0f / POWER);
                Vec3f       position;
                Vec3f       normal;
                for (int k = 0; k < 3; ++k) {
                    const float unit = cube[k] / length;
                    position[k]      = unit * size[k] / 2;
                    normal[k]        = power(unit, POWER - 1.0f) / size[k];
                }
                vertices.push_back(builder.add_vertex(position, (normal.normalised() - bump_slope(position)).normalised(), Vec2f {position[u], position[v]}));
            }
        }
        for (int i = 0; i < STEPS; ++i) {
            for (int j = 0; j < STEPS; ++j) {
                const auto at = [&](int x, int y) { return vertices[static_cast<std::size_t>(x * (STEPS + 1) + y)]; };
                builder.add_quad(at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1));
            }
        }
    }
    return builder.finish();
}

MeshGeometry create_panel(const Vec2f& size) {
    const Vec3f normal {0.0f, 0.0f, 1.0f};
    MeshBuilder builder;
    builder.set_slot("Image");
    const auto corner = [&](float u, float v) { return builder.add_vertex(Vec3f {(u - 0.5f) * size[0], (v - 0.5f) * size[1], 0.0f}, normal, Vec2f {u, v}); };
    const auto a      = corner(0.0f, 0.0f);
    const auto b      = corner(1.0f, 0.0f);
    const auto c      = corner(1.0f, 1.0f);
    const auto d      = corner(0.0f, 1.0f);
    builder.add_quad(a, b, c, d);
    return builder.finish();
}

MeshGeometry create_sea() {
    constexpr int   CELLS = 32;       // per side of the inner square
    constexpr int   RINGS = 4;        // each twice as large as the one before
    constexpr float SIZE  = 16.0f;    // of the inner cells

    const Vec3f normal {0.0f, 1.0f, 0.0f};
    MeshBuilder builder;
    builder.set_slot("Water");
    std::map<std::pair<int, int>, std::uint32_t> vertices;    // by position in inner cells, so that neighbours share them
    const auto                                   vertex = [&](int x, int z) {
        const auto [entry, is_new] = vertices.try_emplace({x, z}, 0u);
        if (is_new) {
            const float world_x = static_cast<float>(x) * SIZE;
            const float world_z = static_cast<float>(z) * SIZE;
            entry->second       = builder.add_vertex(Vec3f {world_x, 0.0f, world_z}, normal, Vec2f {world_x, world_z});
        }
        return entry->second;
    };

    int hole = 0;
    int half = CELLS / 2;
    for (int ring = 0; ring <= RINGS; ++ring) {
        const int step = 1 << ring;
        for (int x = -half; x < half; x += step) {
            for (int z = -half; z < half; z += step) {
                const bool in_x = x >= -hole && x < hole;
                const bool in_z = z >= -hole && z < hole;
                if (in_x && in_z) {
                    continue;    // covered by the smaller cells
                }
                // The corners, counterclockwise when seen from above. An edge to smaller cells has one more vertex in its middle.
                const int                  end_x = x + step;
                const int                  end_z = z + step;
                const int                  half_step = step / 2;
                std::vector<std::uint32_t> outline;
                outline.push_back(vertex(x, end_z));
                if (in_x && end_z == -hole) {
                    outline.push_back(vertex(x + half_step, end_z));
                }
                outline.push_back(vertex(end_x, end_z));
                if (in_z && end_x == -hole) {
                    outline.push_back(vertex(end_x, z + half_step));
                }
                outline.push_back(vertex(end_x, z));
                if (in_x && z == hole) {
                    outline.push_back(vertex(x + half_step, z));
                }
                outline.push_back(vertex(x, z));
                if (in_z && x == hole) {
                    outline.push_back(vertex(x, z + half_step));
                }
                if (outline.size() == 4) {
                    builder.add_quad(outline[0], outline[1], outline[2], outline[3]);
                    continue;
                }
                const auto center = vertex(x + half_step, z + half_step);
                for (std::size_t i = 0; i < outline.size(); ++i) {
                    builder.add_triangle(outline[i], outline[(i + 1) % outline.size()], center);
                }
            }
        }
        hole = half;
        half *= 2;
    }
    return builder.finish();
}

namespace {

/// Soft bumps without a direction, between about -1 and 1.
float bumps(const Vec3f& p, int seed) {
    float sum = 0.0f;
    for (int i = 0; i < 5; ++i) {
        const float angle     = 2.4f * static_cast<float>(i) + 1.7f * static_cast<float>(seed);
        const float height    = std::cos(1.9f * static_cast<float>(i) + 0.8f * static_cast<float>(seed));
        const float side      = std::sqrt(1.0f - height * height);
        const float frequency = 1.5f + 0.75f * static_cast<float>(i);
        sum += std::sin(frequency * (p[0] * std::cos(angle) * side + p[1] * height + p[2] * std::sin(angle) * side) + angle * 5.0f) / (1.0f + 0.5f * static_cast<float>(i));
    }
    return sum / 2.0f;
}

/// A closed surface from a function that returns the position for the way around it and along it, both from 0 to 1.
template <typename Position>
MeshGeometry create_round_surface(const Position& position, int sides, int steps, const Vec2f& uv_scale) {
    constexpr float            STEP = 1e-3f;
    MeshBuilder                builder;
    std::vector<std::uint32_t> vertices;
    builder.set_slot("Block");
    for (int i = 0; i <= steps; ++i) {
        for (int side = 0; side <= sides; ++side) {
            const float u      = static_cast<float>(side) / static_cast<float>(sides);
            const float v      = static_cast<float>(i) / static_cast<float>(steps);
            const float inner  = std::min(std::max(v, 2.0f * STEP), 1.0f - 2.0f * STEP);    // the ends have no direction around them
            const Vec3f around = position(u + STEP, inner) - position(u - STEP, inner);
            const Vec3f along  = position(u, inner + STEP) - position(u, inner - STEP);
            vertices.push_back(builder.add_vertex(position(u, v), around.cross(along).normalised(), Vec2f {u * uv_scale[0], v * uv_scale[1]}));
        }
    }
    for (int i = 0; i < steps; ++i) {
        for (int side = 0; side < sides; ++side) {
            const auto at = [&](int x, int y) { return vertices[static_cast<std::size_t>(y * (sides + 1) + x)]; };
            builder.add_quad(at(side, i), at(side + 1, i), at(side + 1, i + 1), at(side, i + 1));
        }
    }
    return builder.finish();
}

/// A board with slightly bevelled edges. The grain of the texture runs along @p along, half of its length. All three axes are half
/// the size of the board and perpendicular to each other.
void add_board(MeshBuilder& builder, const Vec3f& center, const Vec3f& along, const Vec3f& across, const Vec3f& up) {
    constexpr float BEVEL    = 0.008f;
    const Vec3f     axes[]   = {along, across, up};
    const Vec2f     uv_start = {0.37f * center[0] + 0.71f * center[1] + 0.53f * center[2], 1.31f * center[1] + 0.83f * center[0] - 0.61f * center[2]};
    const auto      unit     = [&](int axis) { return axes[axis].normalised(); };
    const auto      quad     = [&](const Vec3f (&corners)[4], const Vec3f& normal, int u_axis, int v_axis) {
        std::uint32_t vertices[4];
        for (int i = 0; i < 4; ++i) {
            vertices[i] = builder.add_vertex(center + corners[i], normal, uv_start + Vec2f {corners[i].dot(unit(u_axis)), corners[i].dot(unit(v_axis))});
        }
        const bool turned = (corners[1] - corners[0]).cross(corners[2] - corners[0]).dot(normal) < 0.0f;
        builder.add_quad(vertices[0], vertices[turned ? 3 : 1], vertices[2], vertices[turned ? 1 : 3]);
    };
    for (int axis = 0; axis < 3; ++axis) {
        const int   a       = axis == 0 ? 1 : 0;    // the grain, if it is visible on this side
        const int   b       = 3 - axis - a;
        const Vec3f inner_a = axes[a] - unit(a) * BEVEL;
        const Vec3f inner_b = axes[b] - unit(b) * BEVEL;
        for (const float side : {-1.0f, 1.0f}) {
            const Vec3f out = axes[axis] * side;
            quad({out - inner_a - inner_b, out + inner_a - inner_b, out + inner_a + inner_b, out - inner_a + inner_b}, unit(axis) * side, a, b);

            // The bevels to the next axis
            const int   next   = (axis + 1) % 3;
            const int   length = (axis + 2) % 3;
            const Vec3f reach  = axes[length] - unit(length) * BEVEL;
            for (const float other : {-1.0f, 1.0f}) {
                const Vec3f first  = out + (axes[next] - unit(next) * BEVEL) * other;
                const Vec3f second = (axes[axis] - unit(axis) * BEVEL) * side + axes[next] * other;
                quad({first - reach, first + reach, second + reach, second - reach}, (unit(axis) * side + unit(next) * other).normalised(), length, next);
            }
        }
    }
}

}    // namespace

MeshGeometry create_crate(float size) {
    constexpr int   BOARDS    = 6;
    constexpr float BEAM      = 0.075f;    // half the width of the frame
    constexpr float THICKNESS = 0.022f;    // half of it
    const float     half      = size / 2.0f;
    const Vec3f     center {0.0f, half, 0.0f};
    MeshBuilder     builder;
    builder.set_slot("Block");

    const auto add_side = [&](const Vec3f& out, const Vec3f& right, const Vec3f& up) {
        const float width = (half - 2.0f * THICKNESS) / BOARDS;
        for (int i = 0; i < BOARDS; ++i) {
            const float offset = width * static_cast<float>(2 * i + 1 - BOARDS);
            add_board(builder, center + out * (half - 3.0f * THICKNESS) + up * offset, right * (half - 2.0f * THICKNESS), up * (width - 0.004f), out * THICKNESS);
        }
        const Vec3f plane  = center + out * (half - THICKNESS);
        const float inside = half - 2.0f * BEAM;
        for (const float side : {-1.0f, 1.0f}) {
            add_board(builder, plane + up * (side * (half - BEAM)), right * half, up * BEAM, out * THICKNESS);
            add_board(builder, plane + right * (side * (half - BEAM)), up * inside, right * BEAM, out * THICKNESS);
        }
        // Slightly thinner than the frame, its ends disappear in it
        const Vec3f diagonal = (right + up).normalised();
        add_board(builder, plane - out * 0.004f, diagonal * (inside * 1.414f + 0.02f), out.cross(diagonal) * BEAM, out * THICKNESS);
    };
    const Vec3f x {1.0f, 0.0f, 0.0f};
    const Vec3f y {0.0f, 1.0f, 0.0f};
    const Vec3f z {0.0f, 0.0f, 1.0f};
    add_side(x, z * -1.0f, y);
    add_side(x * -1.0f, z, y);
    add_side(z, x, y);
    add_side(z * -1.0f, x * -1.0f, y);
    add_side(y, x, z);
    add_side(y * -1.0f, x, z);
    return builder.finish();
}

MeshGeometry create_log(float length, float radius, int seed) {
    const auto position = [&](float u, float v) {
        constexpr float END   = 0.03f;    // part of the length in which the ends become round
        const float     angle = 2.0f * PI * u;
        const float     to_end = std::min(std::min(v, 1.0f - v) / END, 1.0f);
        const Vec3f     round {std::cos(angle), std::sin(angle), 0.0f};
        const float     z     = v * length;
        const float     bump  = 1.0f + 0.13f * bumps(round * 1.3f + Vec3f {0.0f, 0.0f, z / radius * 0.5f}, seed);
        const float     r     = radius * bump * std::sqrt(1.0f - (1.0f - to_end) * (1.0f - to_end));
        const float     bend  = radius * 0.5f * std::sin(PI * v + static_cast<float>(seed));
        return Vec3f {round[0] * r + bend, round[1] * r, z};
    };
    return create_round_surface(position, 20, 8 + static_cast<int>(3.0f * length / radius), Vec2f {1.0f, 1.0f});
}

MeshGeometry create_stone(int seed) {
    const auto position = [&](float u, float v) {
        const float angle = 2.0f * PI * u;
        const float side  = std::sin(PI * v);
        const Vec3f ball {std::cos(angle) * side, std::sin(angle) * side, -std::cos(PI * v)};
        return ball * (1.0f + 0.16f * bumps(ball * 1.2f, seed) + 0.05f * bumps(ball * 3.0f, seed + 7));
    };
    return create_round_surface(position, 28, 18, Vec2f {0.6f, 0.3f});
}
