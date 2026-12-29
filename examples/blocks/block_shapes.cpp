#include "block_shapes.h"

#include "mesh_builder.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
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

MeshGeometry create_sea(float extent) {
    const Vec3f normal {0.0f, 1.0f, 0.0f};
    MeshBuilder builder;
    builder.set_slot("Water");
    const auto corner = [&](float x, float z) { return builder.add_vertex(Vec3f {x, 0.0f, z}, normal, Vec2f {x, z}); };
    const auto a      = corner(-extent, extent);
    const auto b      = corner(extent, extent);
    const auto c      = corner(extent, -extent);
    const auto d      = corner(-extent, -extent);
    builder.add_quad(a, b, c, d);
    return builder.finish();
}
