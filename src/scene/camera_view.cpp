#include "camera_view.h"

#include "../camera/orthographic_camera.h"
#include "../camera/perspective_camera.h"
#include "../math/transformation.h"
#include "../views/portal.h"

#include <algorithm>
#include <cmath>

std::optional<CameraView> CameraView::from_entity(ecs::ECS& ecs, ecs::EntityID camera, int width, int height) {
    if (camera.id >= ecs.entities.size() || !ecs[camera].valid()) {
        return std::nullopt;
    }
    auto&       entity    = ecs[camera];
    const auto* transform = entity.get<Transformation>();
    if (!transform) {
        return std::nullopt;
    }

    Mat4f projection;
    if (auto* perspective = entity.get<PerspectiveCamera>()) {
        perspective->set_viewport(width, height);
        projection = perspective->projection_matrix();
    } else if (const auto* orthographic = entity.get<OrthographicCamera>()) {
        projection = orthographic->projection_matrix();
    } else {
        return std::nullopt;
    }
    return CameraView {projection.matmul(transform->global_matrix().inverse()), transform->global_position()};
}

std::optional<CameraView> CameraView::through_portal(ecs::ECS& ecs, ecs::EntityID portal, const Vec3f& viewer) {
    const auto* opening  = ecs[portal].get<Portal>();
    const auto* entrance = ecs[portal].get<Transformation>();
    if (!opening || !entrance || opening->exit.id >= ecs.entities.size() || !ecs[opening->exit].valid()) {
        return std::nullopt;
    }
    const auto* exit = ecs[opening->exit].get<Transformation>();
    if (!exit) {
        return std::nullopt;
    }

    // Whoever walks into the front of the entrance comes out of the front of the exit, so between both lies half a turn.
    Mat4f half_turn = Mat4f::eye();
    half_turn(0, 0) = -1.0f;
    half_turn(2, 2) = -1.0f;
    const Mat4f to_opening = half_turn.matmul(exit->global_matrix().inverse());    // from the world behind the portal

    // The camera looks straight at the opening, which lies on the near plane. So nothing between the camera and the
    // exit gets into the image, and the image fits on the opening without any distortion.
    // From behind nobody sees the opening directly, but others may look at the image. They get the view from the front.
    constexpr float MIN_DISTANCE = 0.1f;
    const Mat4f     to_entrance  = entrance->global_matrix().inverse();
    const Vec4f     eye          = to_entrance.matmul(Vec4f {viewer[0], viewer[1], viewer[2], 1.0f});
    const Vec3f     position {eye[0], eye[1], std::max(std::abs(eye[2]), MIN_DISTANCE)};
    const float     right        = opening->size[0] / 2;
    const float     top          = opening->size[1] / 2;
    const Mat4f     projection   = Mat4f().view_frustum(-right - position[0], right - position[0], -top - position[1], top - position[1], position[2],
                                                    position[2] + opening->visible_distance);
    Mat4f           to_camera    = Mat4f::eye();
    to_camera.translate_3d(-position);

    const Vec4f world = to_opening.inverse().matmul(Vec4f {position[0], position[1], position[2], 1.0f});
    return CameraView {projection.matmul(to_camera).matmul(to_opening), Vec3f {world[0], world[1], world[2]}};
}
