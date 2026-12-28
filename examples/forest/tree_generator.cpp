#include "tree_generator.h"

#include "mesh_builder.h"
#include "random.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

constexpr float DEGREES = 3.14159265f / 180.0f;
const Vec3f     UP {0.0f, 1.0f, 0.0f};

struct Branch {
    std::vector<Vec3f> points;
    std::vector<float> radii;
};

Branch grow(Random& random, const Vec3f& start, Vec3f direction, float length, float radius, int steps, float bend, float lift) {
    Branch branch;
    Vec3f  position = start;
    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        branch.points.push_back(position);
        branch.radii.push_back(radius * (1.0f - 0.82f * t));
        direction += Vec3f {random.between(-bend, bend), random.between(-bend, bend) + lift, random.between(-bend, bend)};
        direction = direction.normalised();
        position += direction * (length / static_cast<float>(steps));
    }
    return branch;
}

Vec3f point_at(const Branch& branch, float t) {
    const float place = std::clamp(t, 0.0f, 1.0f) * static_cast<float>(branch.points.size() - 1);
    const auto  index = std::min(static_cast<std::size_t>(place), branch.points.size() - 2);
    const float rest  = place - static_cast<float>(index);
    return branch.points[index] * (1.0f - rest) + branch.points[index + 1] * rest;
}

Vec3f direction_at(const Branch& branch, float t) {
    const auto index = std::min(static_cast<std::size_t>(t * static_cast<float>(branch.points.size() - 1)), branch.points.size() - 2);
    return (branch.points[index + 1] - branch.points[index]).normalised();
}

/// The trunk is wider at the roots.
Branch create_trunk(Random& random, float height, float radius, int steps, float bend) {
    Branch trunk = grow(random, Vec3f {0.0f, -0.4f, 0.0f}, UP, height + 0.4f, radius, steps, bend, 0.06f);
    trunk.radii[0] *= 1.75f;
    trunk.radii[1] *= 1.05f;
    return trunk;
}

}    // namespace

MeshGeometry create_broadleaf(const BroadleafShape& shape, std::uint32_t seed, float detail) {
    Random      random(seed);
    MeshBuilder builder;
    const bool  close = detail > 0.7f;

    builder.set_slot("Bark");
    const Branch trunk = create_trunk(random, shape.height * 0.93f, shape.trunk_radius, 12, 0.055f);
    builder.add_tube(trunk.points, trunk.radii, close ? 12 : 6, Vec2f {2.0f, 0.55f}, 0.75f, 0.45f);

    // The leaves are shaded as if the crown was round.
    const float crown_low    = shape.height * shape.crown_start;
    const Vec3f crown_center = Vec3f {0.0f, crown_low + (shape.height - crown_low) * 0.48f, 0.0f};
    const Vec3f crown_radius {shape.branch_length * 0.95f, (shape.height - crown_low) * 0.58f, shape.branch_length * 0.95f};

    struct Spray {
        Vec3f position;
        Vec3f direction;
        float size;
    };
    std::vector<Spray> sprays;

    float              turn = random.between(0.0f, 6.28f);
    for (int i = 0; i < shape.branches; ++i) {
        const float t = (static_cast<float>(i) + random.between(0.0f, 0.8f)) / static_cast<float>(shape.branches);
        turn += 2.39996f + random.between(-0.35f, 0.35f);    // golden angle: branches rarely lie above each other

        const float height = shape.crown_start + (0.97f - shape.crown_start) * t;
        const float length = shape.branch_length * (0.35f + 0.65f * std::sin(3.14159f * std::pow(0.18f + 0.80f * t, 0.85f))) * random.between(0.8f, 1.15f);
        const float angle  = (shape.branch_angle * (1.1f - 0.55f * t) + random.between(-8.0f, 8.0f)) * DEGREES;
        const Vec3f outward {std::cos(turn), 0.0f, std::sin(turn)};
        const Vec3f start  = point_at(trunk, height);
        const float radius = shape.trunk_radius * (1.0f - 0.8f * height) * 0.52f;
        const auto  branch = grow(random, start, outward * std::sin(angle) + UP * std::cos(angle), length, radius, 6, 0.13f, 0.03f - shape.droop * 0.11f);
        builder.add_tube(branch.points, branch.radii, close ? 6 : 3, Vec2f {1.0f, 0.55f}, 0.5f, 0.75f);

        const int leaves = std::max(2, static_cast<int>(std::lround(static_cast<float>(shape.leaves_per_branch) * detail * (0.55f + 0.45f * length / shape.branch_length))));
        for (int j = 0; j < leaves; ++j) {
            const float place = 0.22f + 0.80f * (static_cast<float>(j) + random.next()) / static_cast<float>(leaves);
            const Vec3f along = direction_at(branch, std::min(place, 0.99f));
            Vec3f       direction = rotated(along, perpendicular(along), random.between(0.35f, 1.0f));
            direction             = rotated(direction, along, random.between(0.0f, 6.28f));
            direction             = (direction + outward * 0.25f - UP * shape.droop * random.between(0.5f, 1.4f)).normalised();
            const Vec3f base      = point_at(branch, place);
            if (close && j % 2 == 0) {
                const auto twig = grow(random, base, direction, shape.leaf_size * 0.5f, radius * 0.22f, 2, 0.1f, 0.0f);
                builder.add_tube(twig.points, twig.radii, 3, Vec2f {1.0f, 0.5f}, 0.7f, 0.8f);
            }
            sprays.push_back(Spray {base, direction, shape.leaf_size * random.between(0.78f, 1.2f) / std::sqrt(std::max(detail, 0.05f))});
        }
    }
    sprays.push_back(Spray {point_at(trunk, 0.96f), UP, shape.leaf_size * 1.1f});

    builder.set_slot("Leaves");
    for (const Spray& spray : sprays) {
        // Two crossed faces, so that a spray is never seen only from its edge
        const Vec3f first_side = rotated(perpendicular(spray.direction), spray.direction, random.between(0.0f, 3.14f));
        const int   faces      = close ? 2 : 1;
        for (int face = 0; face < faces; ++face) {
            const Vec3f side   = rotated(first_side, spray.direction, 1.5f * static_cast<float>(face));
            const Vec3f bend   = side.cross(spray.direction) * (0.14f * spray.size);
            const auto  corner = [&](float u, float v) {
                const Vec3f position = spray.position + side * ((u - 0.5f) * spray.size) + spray.direction * ((v - 0.06f) * spray.size) - bend * (4.0f * (u - 0.5f) * (u - 0.5f));
                const Vec3f relative = (position - crown_center) / crown_radius;
                const float distance = relative.length();
                Vec3f       normal   = relative / std::max(distance, 0.05f);
                normal               = (normal + Vec3f {0.0f, 0.25f, 0.0f}).normalised();
                const float depth    = std::clamp((distance - 0.25f) / 0.75f, 0.0f, 1.0f);
                const float below    = std::clamp(0.62f + 0.38f * relative[1], 0.25f, 1.0f);
                return builder.add_vertex(position, normal, Vec2f {u, v}, (0.28f + 0.72f * depth * depth) * below);
            };
            const auto bottom_left   = corner(0.0f, 0.0f);
            const auto bottom_middle = corner(0.5f, 0.0f);
            const auto bottom_right  = corner(1.0f, 0.0f);
            const auto top_right     = corner(1.0f, 1.0f);
            const auto top_middle    = corner(0.5f, 1.0f);
            const auto top_left      = corner(0.0f, 1.0f);
            builder.add_quad(bottom_left, bottom_middle, top_middle, top_left);
            builder.add_quad(bottom_middle, bottom_right, top_right, top_middle);
        }
    }
    return builder.finish();
}

MeshGeometry create_spruce(const SpruceShape& shape, std::uint32_t seed, float detail) {
    Random      random(seed);
    MeshBuilder builder;
    const bool  close = detail > 0.7f;

    builder.set_slot("Bark");
    const Branch trunk = create_trunk(random, shape.height * 0.97f, shape.trunk_radius, 10, 0.012f);
    builder.add_tube(trunk.points, trunk.radii, close ? 10 : 5, Vec2f {2.0f, 0.55f}, 0.7f, 0.4f);

    const int   whorls   = std::max(11, static_cast<int>(static_cast<float>(shape.whorls) * std::sqrt(detail)));
    const int   branches = std::max(4, static_cast<int>(static_cast<float>(shape.branches_per_whorl) * std::sqrt(detail)));
    float       turn     = 0.0f;
    // Bare, dead twigs below the crown
    for (int i = 0; close && i < 9; ++i) {
        const float angle = random.between(0.0f, 6.28f);
        const Vec3f direction {std::cos(angle), random.between(-0.25f, 0.1f), std::sin(angle)};
        const auto  twig = grow(random, point_at(trunk, random.between(0.05f, 0.16f)), direction.normalised(), random.between(0.5f, 1.3f), 0.022f, 3, 0.12f, -0.03f);
        builder.add_tube(twig.points, twig.radii, 3, Vec2f {1.0f, 0.5f}, 0.5f, 0.6f);
    }

    builder.set_slot("Leaves");
    for (int i = 0; i < whorls; ++i) {
        const float t      = static_cast<float>(i) / static_cast<float>(whorls - 1);
        const float level  = shape.crown_start + (0.985f - shape.crown_start) * std::pow(t, 0.80f);
        const float reach  = shape.branch_length * std::pow(1.0f - t, 0.82f) * (t < 0.08f ? 0.8f : 1.0f) + 0.45f;
        const int   count  = std::max(4, branches - static_cast<int>(t * 3.0f));
        for (int j = 0; j < count; ++j) {
            turn += 6.2831853f / static_cast<float>(count) + random.between(-0.3f, 0.3f);
            const float length = reach * random.between(0.74f, 1.14f);
            const float width  = std::min(length * 0.86f, 1.9f) * (close ? 1.0f : 1.35f);
            const Vec3f outward {std::cos(turn), 0.0f, std::sin(turn)};
            const Vec3f side {-std::sin(turn), 0.0f, std::cos(turn)};
            const Vec3f start = point_at(trunk, level + random.between(-0.012f, 0.012f));
            // Young branches at the top point up, old ones hang down and lift their tips.
            const float rise  = 0.75f * t - 0.36f + random.between(-0.1f, 0.1f);
            const float roll  = random.between(-0.35f, 0.35f);
            std::uint32_t last[3] {};
            constexpr int STEPS = 3;
            for (int k = 0; k <= STEPS; ++k) {
                const float v      = static_cast<float>(k) / STEPS;
                const float sag    = rise * v - 0.42f * (1.0f - t) * v * (1.0f - 0.72f * v);
                const Vec3f middle = start + outward * (length * v) + UP * (length * sag);
                std::uint32_t row[3] {};
                for (int column = 0; column < 3; ++column) {
                    const float u        = 0.5f * static_cast<float>(column);
                    const float across   = (u - 0.5f) * width;
                    const Vec3f position = middle + side * across + UP * (roll * across - 0.30f * std::abs(across));
                    const Vec3f normal   = (outward * (0.35f + 0.55f * v) + side * (across / width * 0.7f) + UP * 0.75f).normalised();
                    row[column]          = builder.add_vertex(position, normal, Vec2f {u, v}, (0.20f + 0.80f * v) * (0.62f + 0.38f * t));
                }
                if (k > 0) {
                    builder.add_quad(last[0], last[1], row[1], row[0]);
                    builder.add_quad(last[1], last[2], row[2], row[1]);
                }
                std::copy(std::begin(row), std::end(row), std::begin(last));
            }
        }
    }
    return builder.finish();
}
