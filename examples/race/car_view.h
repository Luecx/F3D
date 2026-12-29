#pragma once

#include "car_state.h"
#include "components/instances.h"
#include "ecs/ecs.h"
#include "resources/model_data.h"
#include "resources/resource_handle.h"

#include <array>

/** @brief The entities that show a car. */
class CarView {
    public:
    CarView(ecs::ECS& ecs, const ResourceHandle<ModelData>& body, const ResourceHandle<ModelData>& wheel, bool casts_shadows);

    void show(const Pose& pose, const std::array<WheelState, 4>& wheels);
    void hide();

    private:
    void                      set_visible(bool visible);

    ecs::ECS&                 ecs_;
    ecs::EntityID             body_entity_;
    ecs::EntityID             wheel_entity_;
    InstanceId                body_;
    std::array<InstanceId, 4> wheels_;
};
