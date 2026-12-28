#include "plant_generator.h"

#include "mesh_builder.h"
#include "random.h"

#include <algorithm>
#include <cmath>

namespace {

const Vec3f UP {0.0f, 1.0f, 0.0f};

/// A bent blade that gets thinner towards its tip.
void add_blade(MeshBuilder& builder, const Vec3f& base, const Vec3f& lean, float height, float width, float bend, int steps) {
    const Vec3f   side = UP.cross(lean).normalised();
    std::uint32_t last_left  = 0;
    std::uint32_t last_right = 0;
    for (int i = 0; i <= steps; ++i) {
        const float t         = static_cast<float>(i) / static_cast<float>(steps);
        const Vec3f middle    = base + UP * (height * (t - 0.28f * bend * t * t)) + lean * (height * bend * t * t);
        const float half      = 0.5f * width * (1.0f - std::pow(t, 1.6f));
        const Vec3f normal    = (UP * 0.85f + lean * 0.3f).normalised();    // like the ground, so that a meadow is evenly lit
        const float occlusion = 0.25f + 0.75f * t;
        const auto  left      = builder.add_vertex(middle - side * half, (normal - side * 0.35f).normalised(), Vec2f {0.0f, t}, occlusion);
        if (i == steps) {
            builder.add_triangle(last_left, last_right, left);
            return;
        }
        const auto right = builder.add_vertex(middle + side * half, (normal + side * 0.35f).normalised(), Vec2f {1.0f, t}, occlusion);
        if (i > 0) {
            builder.add_quad(last_left, last_right, right, left);
        }
        last_left  = left;
        last_right = right;
    }
}

Vec3f horizontal(float angle) {
    return Vec3f {std::cos(angle), 0.0f, std::sin(angle)};
}

}    // namespace

MeshGeometry create_grass(std::uint32_t seed, int blades, float height, float radius, float blade_width) {
    Random      random(seed);
    MeshBuilder builder;
    builder.set_slot("Leaves");
    for (int i = 0; i < blades; ++i) {
        const Vec3f base = horizontal(random.between(0.0f, 6.28f)) * (radius * std::sqrt(random.next()));
        const Vec3f lean = (horizontal(random.between(0.0f, 6.28f)) + base / radius * 0.5f).normalised();
        add_blade(builder, base - UP * 0.03f, lean, height * random.between(0.45f, 1.0f), blade_width * random.between(0.7f, 1.2f), random.between(0.15f, 0.75f), 3);
    }
    return builder.finish();
}

MeshGeometry create_fern(std::uint32_t seed, int fronds, float length) {
    Random      random(seed);
    MeshBuilder builder;
    builder.set_slot("Leaves");
    float turn = random.between(0.0f, 6.28f);
    for (int i = 0; i < fronds; ++i) {
        turn += 6.2831853f / static_cast<float>(fronds) + random.between(-0.25f, 0.25f);
        const Vec3f   outward = horizontal(turn);
        const Vec3f   side    = outward.cross(UP);
        const float   size    = length * random.between(0.7f, 1.1f);
        const float   steep   = random.between(0.75f, 1.25f);
        constexpr int STEPS   = 6;
        std::uint32_t last[3] {};
        for (int k = 0; k <= STEPS; ++k) {
            const float   t = static_cast<float>(k) / STEPS;
            const Vec3f   middle = outward * (size * (0.35f * t + 0.5f * t * t)) + UP * (size * (steep * t - (steep * 0.62f + 0.15f) * t * t) - 0.02f);
            std::uint32_t row[3] {};
            for (int column = 0; column < 3; ++column) {
                const float u        = 0.5f * static_cast<float>(column);
                const float across   = (u - 0.5f) * size * 0.5f;
                const Vec3f position = middle + side * across - UP * (0.35f * std::abs(across));
                const Vec3f normal   = (UP + outward * 0.35f * t + side * (across / size)).normalised();
                row[column]          = builder.add_vertex(position, normal, Vec2f {u, t}, 0.25f + 0.75f * t);
            }
            if (k > 0) {
                builder.add_quad(last[0], last[1], row[1], row[0]);
                builder.add_quad(last[1], last[2], row[2], row[1]);
            }
            std::copy(std::begin(row), std::end(row), std::begin(last));
        }
    }
    return builder.finish();
}

MeshGeometry create_bush(std::uint32_t seed, int sprays, float size) {
    Random      random(seed);
    MeshBuilder builder;
    builder.set_slot("Leaves");
    for (int i = 0; i < sprays; ++i) {
        const Vec3f outward   = horizontal(random.between(0.0f, 6.28f));
        const Vec3f direction = (outward * random.between(0.2f, 1.1f) + UP * random.between(0.35f, 1.0f)).normalised();
        const Vec3f base      = direction * (size * random.between(0.0f, 0.55f)) - UP * 0.1f;
        const Vec3f side      = rotated(perpendicular(direction), direction, random.between(0.0f, 3.14f));
        const float length    = size * random.between(0.55f, 0.85f);
        const auto  corner    = [&](float u, float v) {
            const Vec3f position = base + side * ((u - 0.5f) * length) + direction * (v * length);
            const Vec3f normal   = (position / size + UP * 0.4f).normalised();
            return builder.add_vertex(position, normal, Vec2f {u, v}, std::clamp(0.2f + 0.8f * position.length() / size, 0.2f, 1.0f));
        };
        const auto a = corner(0.0f, 0.0f);
        const auto b = corner(1.0f, 0.0f);
        const auto c = corner(1.0f, 1.0f);
        const auto d = corner(0.0f, 1.0f);
        builder.add_quad(a, b, c, d);
    }
    return builder.finish();
}

MeshGeometry create_flowers(std::uint32_t seed, int count, float height, float radius) {
    Random      random(seed);
    MeshBuilder builder;
    for (int i = 0; i < count; ++i) {
        const Vec3f base = horizontal(random.between(0.0f, 6.28f)) * (radius * std::sqrt(random.next()));
        const Vec3f lean = horizontal(random.between(0.0f, 6.28f));
        const float size = height * random.between(0.6f, 1.0f);
        builder.set_slot("Leaves");
        add_blade(builder, base, lean, size, 0.012f, 0.15f, 2);

        builder.set_slot("Petals");
        const Vec3f   head   = base + UP * (size * 0.95f) + lean * (size * 0.14f);
        const Vec3f   normal = (UP + lean * 0.5f).normalised();
        const Vec3f   side   = perpendicular(normal);
        constexpr int PETALS = 6;
        for (int petal = 0; petal < PETALS; ++petal) {
            const float turn = 6.2831853f * static_cast<float>(petal) / PETALS;
            const Vec3f out  = rotated(side, normal, turn);
            const Vec3f next = normal.cross(out);
            const float l    = 0.032f;
            const auto  a    = builder.add_vertex(head, normal, Vec2f {0.5f, 0.0f}, 0.6f);
            const auto  b    = builder.add_vertex(head + out * (l * 0.7f) + next * (l * 0.3f) + normal * (l * 0.2f), normal, Vec2f {1.0f, 0.7f});
            const auto  c    = builder.add_vertex(head + out * l + normal * (l * 0.15f), normal, Vec2f {0.5f, 1.0f});
            const auto  d    = builder.add_vertex(head + out * (l * 0.7f) - next * (l * 0.3f) + normal * (l * 0.2f), normal, Vec2f {0.0f, 0.7f});
            builder.add_quad(a, b, c, d);
        }
    }
    return builder.finish();
}
