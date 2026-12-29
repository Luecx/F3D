#include "car_view.h"

#include "car_shape.h"
#include "components/model_component.h"

CarView::CarView(ecs::ECS& ecs, const ResourceHandle<ModelData>& body, const ResourceHandle<ModelData>& wheel, bool casts_shadows)
    : ecs_(ecs) {
    body_entity_ = ecs.spawn(true);
    ecs[body_entity_].assign<ModelComponent>(body, casts_shadows);
    ecs[body_entity_].assign<Instances>();
    body_         = ecs[body_entity_].get<Instances>()->add(Mat4f::eye());

    wheel_entity_ = ecs.spawn(true);
    ecs[wheel_entity_].assign<ModelComponent>(wheel, casts_shadows);
    ecs[wheel_entity_].assign<Instances>();
    for (InstanceId& id : wheels_) {
        id = ecs[wheel_entity_].get<Instances>()->add(Mat4f::eye());
    }
}

void CarView::show(const Pose& pose, const std::array<WheelState, 4>& wheels) {
    set_visible(true);
    ecs_[body_entity_].get<Instances>()->set_transform(body_, pose.matrix());
    const auto mounts = CarShape::mounts();
    for (std::size_t i = 0; i < wheels.size(); ++i) {
        Pose local;
        local.position = mounts[i] - Vec3f {0.0f, CarShape::TRAVEL - wheels[i].compression, 0.0f};
        local.rotation = Mat3f::rot_y(wheels[i].steering).matmul(Mat3f::rot_x(-wheels[i].rotation));
        ecs_[wheel_entity_].get<Instances>()->set_transform(wheels_[i], pose.combined(local).matrix());
    }
}

void CarView::hide() {
    set_visible(false);
}

void CarView::set_visible(bool visible) {
    ecs_[body_entity_].get<Instances>()->set_visible(body_, visible);
    for (const InstanceId id : wheels_) {
        ecs_[wheel_entity_].get<Instances>()->set_visible(id, visible);
    }
}
