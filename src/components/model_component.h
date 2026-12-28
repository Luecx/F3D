#pragma once

#include "../ecs/ecs.h"
#include "../resources/model_data.h"
#include "../resources/resource_handle.h"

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
};
