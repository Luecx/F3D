#include "scenery_mesh.h"

#include "random.h"
#include "shapes.h"
#include "track_piece.h"

#include <cmath>

MeshGeometry create_gate() {
    constexpr float POST   = TrackPiece::HALF_WIDTH + 1.5f;
    constexpr float HEIGHT = 7.6f;

    MeshBuilder     builder;
    builder.set_slot("Post");
    for (const float side : {-1.0f, 1.0f}) {
        add_box(builder, Vec3f {side * POST, (HEIGHT - 3.0f) / 2.0f, 0.0f}, Vec3f {0.28f, (HEIGHT + 3.0f) / 2.0f, 0.28f});
    }
    add_box(builder, Vec3f {0.0f, HEIGHT - 0.95f, -0.05f}, Vec3f {POST, 1.02f, 0.18f});
    builder.set_slot("Banner");
    Pose pose;
    pose.position = Vec3f {0.0f, HEIGHT - 0.95f, 0.14f};
    add_panel(builder, pose, Vec2f {7.0f, 0.875f});
    return builder.finish();
}

MeshGeometry create_pillar() {
    MeshBuilder builder;
    builder.set_slot("Concrete");
    add_box(builder, Vec3f {0.0f, 0.5f, 0.0f}, Vec3f {0.5f, 0.5f, 0.5f});
    return builder.finish();
}

MeshGeometry create_curve_sign(bool to_the_left) {
    MeshBuilder builder;
    builder.set_slot("Post");
    for (const float side : {-1.0f, 1.0f}) {
        add_box(builder, Vec3f {side * 1.1f, 0.6f, -0.08f}, Vec3f {0.06f, 1.1f, 0.06f});
    }
    add_box(builder, Vec3f {0.0f, 1.75f, -0.04f}, Vec3f {1.66f, 0.86f, 0.03f});
    builder.set_slot("Sign");
    const float side = to_the_left ? 1.0f : -1.0f;
    const Vec3f normal {0.0f, 0.0f, 1.0f};
    const auto  corner = [&](float x, float y) { return builder.add_vertex(Vec3f {x * 1.6f, 1.75f + y * 0.8f, 0.0f}, normal, Vec2f {0.5f + 0.5f * x * side, 0.5f + 0.5f * y}); };
    const auto  a      = corner(-1.0f, -1.0f);
    const auto  b      = corner(1.0f, -1.0f);
    const auto  c      = corner(1.0f, 1.0f);
    const auto  d      = corner(-1.0f, 1.0f);
    builder.add_quad(a, b, c, d);
    return builder.finish();
}

MeshGeometry create_grandstand() {
    constexpr int   ROWS   = 9;
    constexpr float WIDTH  = 14.0f;    // half
    constexpr float RISE   = 0.55f;
    constexpr float DEPTH  = 0.95f;
    const char*     COLORS[] = {"SeatsA", "SeatsB", "SeatsC"};

    MeshBuilder     builder;
    Random          random(5);
    for (int row = 0; row < ROWS; ++row) {
        const float top = 1.2f + RISE * static_cast<float>(row);
        const float z   = DEPTH * static_cast<float>(row);
        builder.set_slot("Concrete");
        add_box(builder, Vec3f {0.0f, top / 2.0f, z}, Vec3f {WIDTH, top / 2.0f, DEPTH / 2.0f});
        for (float x = -WIDTH + 0.5f; x < WIDTH - 0.3f; x += 0.62f) {
            if (random.next() < 0.25f) {
                continue;    // free seat
            }
            builder.set_slot(COLORS[random.index(3)]);
            const float height = random.between(0.38f, 0.46f);
            add_box(builder, Vec3f {x, top + height, z}, Vec3f {0.19f, height, 0.14f});
            builder.set_slot("Skin");
            add_box(builder, Vec3f {x, top + 2.0f * height + 0.13f, z}, Vec3f {0.10f, 0.13f, 0.11f});
        }
    }
    // Roof
    const float back = DEPTH * ROWS;
    builder.set_slot("Post");
    for (const float x : {-WIDTH + 0.3f, 0.0f, WIDTH - 0.3f}) {
        add_box(builder, Vec3f {x, 4.6f, back}, Vec3f {0.16f, 4.6f, 0.16f});
    }
    Pose roof;
    roof.position = Vec3f {0.0f, 9.2f, back * 0.5f};
    roof.rotation = Mat3f::rot_x(0.10f);
    builder.set_slot("Roof");
    add_box(builder, roof, Vec3f {WIDTH + 0.6f, 0.09f, back * 0.5f + 1.0f});
    return builder.finish();
}

MeshGeometry create_landscape_tile(const Landscape& landscape, float min_x, float min_z, float size, float spacing) {
    const auto  cells = static_cast<std::uint32_t>(std::lround(size / spacing));
    MeshBuilder builder;
    builder.set_slot("Ground");
    for (std::uint32_t row = 0; row <= cells; ++row) {
        for (std::uint32_t column = 0; column <= cells; ++column) {
            const float x = min_x + spacing * static_cast<float>(column);
            const float z = min_z + spacing * static_cast<float>(row);
            builder.add_vertex(Vec3f {x, landscape.height(x, z), z}, landscape.normal(x, z), Vec2f {x, z});
        }
    }
    for (std::uint32_t row = 0; row < cells; ++row) {
        for (std::uint32_t column = 0; column < cells; ++column) {
            const std::uint32_t corner = row * (cells + 1) + column;
            builder.add_quad(corner, corner + cells + 1, corner + cells + 2, corner + 1);
        }
    }
    return builder.finish();
}
