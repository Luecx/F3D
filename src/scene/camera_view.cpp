#include "camera_view.h"

#include "../camera/orthographic_camera.h"
#include "../camera/perspective_camera.h"
#include "../math/transformation.h"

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
