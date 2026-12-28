#include "rock_generator.h"

#include "mesh_builder.h"
#include "random.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

namespace {

using Triangle = std::array<std::uint32_t, 3>;

/// A ball of equal triangles.
void create_sphere(int subdivisions, std::vector<Vec3f>& points, std::vector<Triangle>& triangles) {
    const float t = (1.0f + std::sqrt(5.0f)) / 2.0f;
    points        = {{-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0}, {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t}, {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
    triangles     = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
                     {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
    for (Vec3f& point : points) {
        point.normalise();
    }
    for (int i = 0; i < subdivisions; ++i) {
        std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> middles;
        const auto middle = [&](std::uint32_t a, std::uint32_t b) {
            const auto [entry, is_new] = middles.try_emplace(std::minmax(a, b), static_cast<std::uint32_t>(points.size()));
            if (is_new) {
                points.push_back((points[a] + points[b]).normalised());
            }
            return entry->second;
        };
        std::vector<Triangle> finer;
        for (const Triangle& triangle : triangles) {
            const auto ab = middle(triangle[0], triangle[1]);
            const auto bc = middle(triangle[1], triangle[2]);
            const auto ca = middle(triangle[2], triangle[0]);
            finer.insert(finer.end(), {{triangle[0], ab, ca}, {triangle[1], bc, ab}, {triangle[2], ca, bc}, {ab, bc, ca}});
        }
        triangles = std::move(finer);
    }
}

}    // namespace

MeshGeometry create_rock(std::uint32_t seed, int subdivisions) {
    Random                random(seed);
    std::vector<Vec3f>    points;
    std::vector<Triangle> triangles;
    create_sphere(subdivisions, points, triangles);

    // Planes cut pieces off the ball.
    std::vector<std::pair<Vec3f, float>> cuts;
    for (int i = 0; i < 15; ++i) {
        const Vec3f direction {random.between(-1.0f, 1.0f), random.between(-0.8f, 1.0f), random.between(-1.0f, 1.0f)};
        cuts.emplace_back(direction.normalised(), random.between(0.62f, 0.92f));
    }
    const float offset = random.between(0.0f, 100.0f);
    const Vec3f stretch {random.between(0.85f, 1.25f), random.between(0.6f, 0.85f), random.between(0.8f, 1.1f)};
    for (Vec3f& point : points) {
        float radius = 1.0f;
        for (const auto& [direction, distance] : cuts) {
            const float facing = point.dot(direction);
            if (facing > 0.05f) {
                // The soft minimum rounds the edges.
                const float cut = distance / facing;
                const float h   = std::clamp(0.5f + 0.5f * (radius - cut) / 0.07f, 0.0f, 1.0f);
                radius          = radius * (1.0f - h) + cut * h - 0.07f * h * (1.0f - h);
            }
        }
        const float bumps = layered_noise(point[0] * 2.3f + offset + point[1] * 1.7f, point[2] * 2.3f - point[1] * 1.9f, 4) - 0.5f;
        point             = point * (radius + 0.16f * bumps) * stretch;
    }

    std::vector<Vec3f> normals(points.size());
    for (const Triangle& triangle : triangles) {
        const Vec3f normal = (points[triangle[1]] - points[triangle[0]]).cross(points[triangle[2]] - points[triangle[0]]);
        for (const std::uint32_t corner : triangle) {
            normals[corner] += normal;
        }
    }
    MeshBuilder builder;
    builder.set_slot("Ground");
    for (std::size_t i = 0; i < points.size(); ++i) {
        builder.add_vertex(points[i], normals[i].normalised(), Vec2f {points[i][0], points[i][2]}, std::clamp(0.75f + 0.5f * points[i][1], 0.35f, 1.0f));
    }
    for (const Triangle& triangle : triangles) {
        builder.add_triangle(triangle[0], triangle[1], triangle[2]);
    }
    return builder.finish();
}
