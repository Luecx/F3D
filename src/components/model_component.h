#pragma once

#include "../ecs/ecs.h"
#include "../resources/model_data.h"
#include "../resources/resource_handle.h"

#include <limits>
#include <utility>

/** @brief Says what an entity looks like. Where it is drawn is decided by its Instances. */
struct ModelComponent : public ecs::ComponentOf<ModelComponent> {
    explicit ModelComponent(ResourceHandle<ModelData> model, bool casts_shadows = true, bool double_sided = false)
        : model(std::move(model))
        , casts_shadows(casts_shadows)
        , double_sided(double_sided) {}

    ResourceHandle<ModelData> model;
    bool                      casts_shadows;
    bool                      double_sided;    ///< Also draws back faces, e.g. for leaves.

    // The entity is only drawn while the camera is at least min_distance and less than max_distance away from the
    // box around its instances. Two entities with matching distances switch between a detailed and a simple model.
    // Shadows do not depend on the camera, so only one of the two should cast them.
    float min_distance {0.0f};
    float max_distance {std::numeric_limits<float>::infinity()};
};
