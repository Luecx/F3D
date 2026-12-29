#include "check.h"
#include "ecs/ecs.h"
#include "math/bounding_box.h"
#include "math/compose_transform.h"
#include "math/frustum.h"
#include "math/transformation.h"
#include "scene/camera_view.h"
#include "views/portal.h"

namespace {

bool near(const Vec3f& a, const Vec3f& b) {
    return (a - b).length() < 1e-4f;
}

BoundingBox unit_box() {
    BoundingBox box;
    box.add(Vec3f {-0.5f, -0.5f, -0.5f});
    box.add(Vec3f {0.5f, 0.5f, 0.5f});
    return box;
}

void children_follow_their_parent() {
    ecs::ECS   scene;
    const auto parent = scene.spawn(true);
    const auto child  = scene.spawn(true);
    scene[parent].assign<Transformation>(Vec3f {1.0f, 0.0f, 0.0f}, Vec3f {0.0f, 90.0f, 0.0f});
    scene[child].assign<Transformation>(Vec3f {0.0f, 0.0f, 2.0f});
    scene[child].get<Transformation>()->set_parent(parent);
    CHECK(near(scene[child].get<Transformation>()->global_position(), Vec3f {3.0f, 0.0f, 0.0f}));

    scene[parent].get<Transformation>()->set_position(Vec3f {0.0f, 5.0f, 0.0f});
    CHECK(near(scene[child].get<Transformation>()->global_position(), Vec3f {2.0f, 5.0f, 0.0f}));

    scene.destroy_entity(parent);
    CHECK(near(scene[child].get<Transformation>()->global_position(), Vec3f {0.0f, 0.0f, 2.0f}));
}

void look_at_points_the_negative_z_axis_at_the_target() {
    const auto transform = Transformation::look_at(Vec3f {3.0f, 4.0f, 5.0f}, Vec3f {0.0f, 0.0f, 0.0f});
    const auto expected  = Vec3f {-3.0f, -4.0f, -5.0f}.normalised();
    CHECK(near(-transform.global_zaxis(), expected));
}

void boxes_are_transformed() {
    const BoundingBox box = unit_box().transformed(compose_transform(Vec3f {10.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 90.0f}, Vec3f {4.0f, 1.0f, 1.0f}));
    CHECK(near(box.min(), Vec3f {9.5f, -2.0f, -0.5f}));
    CHECK(near(box.max(), Vec3f {10.5f, 2.0f, 0.5f}));
    CHECK(BoundingBox().transformed(Mat4f::eye()).empty());
}

void frustum_skips_what_is_outside() {
    const Frustum frustum(Mat4f().view_perspective(60.0f, 1.0f, 0.1f, 100.0f));    // looks along -z
    const auto    at = [](float x, float y, float z) { return unit_box().transformed(compose_transform({x, y, z}, {0, 0, 0}, {1, 1, 1})); };
    CHECK(frustum.intersects(at(0, 0, -10)));
    CHECK(!frustum.intersects(at(0, 0, 10)));
    CHECK(!frustum.intersects(at(0, 0, -110)));
    CHECK(!frustum.intersects(at(20, 0, -10)));
    CHECK(frustum.intersects(at(6, 0, -10)));    // only partly visible
    CHECK(!frustum.intersects(BoundingBox()));
}

void views_along_an_axis_can_be_inverted() {
    const Mat4f projection = Mat4f().view_perspective(60.0f, 1.8f, 0.25f, 1600.0f);
    bool        exact      = true;
    for (int i = -2000; i < 2000; ++i) {
        // Almost exactly along the x axis, the first element of the matrix is tiny there.
        const float yaw = 1.5707963f + static_cast<float>(i) * 1e-7f;
        const Vec3f position {-100.0f, 3.0f, -230.0f};
        const auto  camera          = Transformation::look_at(position, position + Vec3f {-std::sin(yaw), -0.05f, -std::cos(yaw)});
        const Mat4f view_projection = projection.matmul(camera.global_matrix().inverse());
        const Mat4f product         = view_projection.matmul(view_projection.inverse());
        for (int j = 0; j < 16; ++j) {
            exact = exact && std::abs(product(j / 4, j % 4) - (j % 5 == 0 ? 1.0f : 0.0f)) < 0.02f;
        }
    }
    CHECK(exact);
}

/// Whoever stands to the right of the entrance looks from the other side at the exit. The opening fills the image.
void portal_cameras_look_through_the_exit() {
    ecs::ECS   scene;
    const auto entrance = scene.spawn(true);
    const auto exit     = scene.spawn(true);
    scene[entrance].assign<Transformation>();
    scene[exit].assign<Transformation>(Vec3f {100.0f, 0.0f, 0.0f}, Vec3f {0.0f, 90.0f, 0.0f});    // its front faces along x
    CHECK(!CameraView::through_portal(scene, entrance, Vec3f {0.0f, 0.0f, 5.0f}));
    scene[entrance].assign<Portal>(exit, Vec2f {2.0f, 4.0f});
    const auto view = CameraView::through_portal(scene, entrance, Vec3f {1.0f, 3.0f, 5.0f});
    CHECK(view.has_value());
    if (!view) {
        return;
    }
    CHECK(near(view->position, Vec3f {95.0f, 3.0f, 1.0f}));
    const auto on_screen = [&](const Vec3f& point) {
        const Vec4f clip = view->view_projection.matmul(Vec4f {point[0], point[1], point[2], 1.0f});
        return Vec3f {clip[0], clip[1], clip[2]} / clip[3];
    };
    CHECK(near(on_screen(Vec3f {100.0f, -2.0f, -1.0f}), Vec3f {-1.0f, -1.0f, -1.0f}));
    CHECK(near(on_screen(Vec3f {100.0f, 2.0f, 1.0f}), Vec3f {1.0f, 1.0f, -1.0f}));
}

}    // namespace

int main() {
    children_follow_their_parent();
    look_at_points_the_negative_z_axis_at_the_target();
    boxes_are_transformed();
    frustum_skips_what_is_outside();
    views_along_an_axis_can_be_inverted();
    portal_cameras_look_through_the_exit();
    return check::result();
}
