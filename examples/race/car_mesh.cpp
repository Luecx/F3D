#include "car_mesh.h"

#include "car_shape.h"
#include "shapes.h"

#include <cmath>

MeshGeometry create_car_body() {
    MeshBuilder builder;

    // Nose, cockpit and engine cover in one piece
    builder.set_slot("Paint");
    add_loft(builder,
             {{-2.42f, 0.0f, -0.10f, 0.10f, 0.03f, 2.6f},
              {-2.36f, 0.0f, -0.09f, 0.17f, 0.06f, 2.6f},
              {-2.10f, 0.0f, -0.06f, 0.24f, 0.10f, 2.8f},
              {-1.60f, 0.0f, -0.01f, 0.31f, 0.16f, 3.0f},
              {-1.00f, 0.0f, 0.04f, 0.40f, 0.22f, 3.2f},
              {-0.45f, 0.0f, 0.08f, 0.48f, 0.27f, 3.2f},
              {0.20f, 0.0f, 0.11f, 0.50f, 0.31f, 3.0f},
              {0.80f, 0.0f, 0.13f, 0.46f, 0.34f, 2.8f},
              {1.40f, 0.0f, 0.11f, 0.36f, 0.27f, 2.8f},
              {1.95f, 0.0f, 0.08f, 0.24f, 0.17f, 2.8f},
              {2.05f, 0.0f, 0.08f, 0.18f, 0.12f, 2.8f}},
             28);
    // Fin behind the driver
    add_loft(builder,
             {{0.35f, 0.0f, 0.50f, 0.10f, 0.14f, 2.4f}, {0.55f, 0.0f, 0.55f, 0.13f, 0.17f, 2.4f}, {1.10f, 0.0f, 0.45f, 0.07f, 0.20f, 2.2f}, {1.90f, 0.0f, 0.30f, 0.02f, 0.16f, 2.0f}},
             16);
    for (const float side : {-1.0f, 1.0f}) {
        // Side pods
        add_loft(builder,
                 {{-0.55f, side * 0.62f, -0.02f, 0.20f, 0.16f, 3.6f},
                  {-0.30f, side * 0.65f, 0.00f, 0.25f, 0.20f, 3.6f},
                  {0.35f, side * 0.63f, 0.00f, 0.25f, 0.20f, 3.4f},
                  {0.75f, side * 0.52f, -0.02f, 0.20f, 0.16f, 3.0f},
                  {1.05f, side * 0.40f, -0.04f, 0.12f, 0.10f, 2.6f}},
                 18);
    }

    builder.set_slot("Glass");
    add_loft(builder,
             {{-0.72f, 0.0f, 0.24f, 0.10f, 0.03f, 2.0f},
              {-0.55f, 0.0f, 0.32f, 0.22f, 0.10f, 2.2f},
              {-0.25f, 0.0f, 0.40f, 0.29f, 0.18f, 2.2f},
              {0.10f, 0.0f, 0.43f, 0.29f, 0.21f, 2.2f},
              {0.45f, 0.0f, 0.42f, 0.22f, 0.18f, 2.2f},
              {0.60f, 0.0f, 0.40f, 0.12f, 0.12f, 2.2f}},
             20);

    builder.set_slot("Carbon");
    add_box(builder, Vec3f {0.0f, -0.24f, 0.15f}, Vec3f {0.80f, 0.025f, 1.15f});    // floor
    add_box(builder, Vec3f {0.0f, -0.20f, 1.55f}, Vec3f {0.42f, 0.025f, 0.40f});    // diffuser
    for (const float side : {-1.0f, 1.0f}) {
        add_box(builder, Vec3f {side * 0.64f, 0.0f, -0.555f}, Vec3f {0.15f, 0.11f, 0.02f});    // air intake
        add_box(builder, Vec3f {side * 0.22f, 0.42f, 1.95f}, Vec3f {0.02f, 0.27f, 0.10f});     // carries the rear wing
        add_box(builder, Vec3f {side * 0.18f, -0.18f, -2.25f}, Vec3f {0.02f, 0.08f, 0.12f});
        for (std::size_t i = side < 0.0f ? 0 : 1; i < 4; i += 2) {
            // Two arms to the resting position of each wheel
            const Vec3f mount = CarShape::mounts()[i];
            for (const float offset : {-0.22f, 0.22f}) {
                for (const float height : {-0.10f, 0.06f}) {
                    builder.add_tube({Vec3f {side * 0.25f, height + 0.08f, mount[2] + offset}, Vec3f {side * 0.74f, height - 0.09f, mount[2]}}, {0.022f, 0.022f}, 8, Vec2f {1.0f, 1.0f}, 1.0f, 1.0f);
                }
            }
        }
    }

    builder.set_slot("Stripe");
    // Front and rear wing with their end plates
    Pose front;
    front.position = Vec3f {0.0f, -0.25f, -2.28f};
    front.rotation = Mat3f::rot_x(-0.10f);
    add_box(builder, front, Vec3f {0.98f, 0.018f, 0.20f});
    front.position = Vec3f {0.0f, -0.17f, -2.10f};
    front.rotation = Mat3f::rot_x(-0.35f);
    add_box(builder, front, Vec3f {0.96f, 0.014f, 0.10f});
    Pose rear;
    rear.position = Vec3f {0.0f, 0.70f, 1.98f};
    rear.rotation = Mat3f::rot_x(-0.14f);
    add_box(builder, rear, Vec3f {0.86f, 0.022f, 0.20f});
    rear.position = Vec3f {0.0f, 0.79f, 2.16f};
    rear.rotation = Mat3f::rot_x(-0.55f);
    add_box(builder, rear, Vec3f {0.86f, 0.016f, 0.10f});
    for (const float side : {-1.0f, 1.0f}) {
        add_box(builder, Vec3f {side * 0.98f, -0.20f, -2.20f}, Vec3f {0.015f, 0.11f, 0.29f});
        add_box(builder, Vec3f {side * 0.87f, 0.66f, 2.02f}, Vec3f {0.015f, 0.20f, 0.28f});
    }

    builder.set_slot("Light");
    add_box(builder, Vec3f {0.0f, 0.10f, 2.06f}, Vec3f {0.11f, 0.05f, 0.02f});
    add_box(builder, Vec3f {-0.87f, 0.80f, 2.31f}, Vec3f {0.016f, 0.05f, 0.012f});
    add_box(builder, Vec3f {0.87f, 0.80f, 2.31f}, Vec3f {0.016f, 0.05f, 0.012f});
    return builder.finish();
}

MeshGeometry create_wheel() {
    constexpr float R      = CarShape::WHEEL_RADIUS;
    constexpr int   SIDES  = 32;
    constexpr int   SPOKES = 5;

    MeshBuilder     builder;
    builder.set_slot("Rubber");
    add_lathe(builder, {{-0.150f, 0.215f}, {-0.170f, 0.250f}, {-0.170f, R - 0.045f}, {-0.140f, R - 0.008f}, {-0.05f, R}, {0.05f, R}, {0.140f, R - 0.008f}, {0.170f, R - 0.045f}, {0.170f, 0.250f}, {0.150f, 0.215f}}, SIDES);
    builder.set_slot("Rim");
    add_lathe(builder, {{0.150f, 0.215f}, {0.150f, 0.195f}, {0.05f, 0.180f}, {-0.05f, 0.180f}, {-0.150f, 0.195f}, {-0.150f, 0.215f}}, SIDES);
    add_lathe(builder, {{-0.115f, 0.001f}, {-0.115f, 0.050f}, {0.115f, 0.050f}, {0.115f, 0.001f}}, 16);
    for (int i = 0; i < SPOKES; ++i) {
        Pose pose;
        pose.rotation = Mat3f::rot_x(6.2831853f * static_cast<float>(i) / SPOKES);
        pose.position = pose.up() * 0.115f;
        add_box(builder, pose, Vec3f {0.085f, 0.075f, 0.024f});
    }
    return builder.finish();
}
