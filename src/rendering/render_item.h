#pragma once

#include "../components/instances.h"
#include "../math/bounding_box.h"
#include "../resources/model_data.h"

/** @brief An entity that can be drawn in this frame. Only refers to data owned by the ECS and the resources. */
struct RenderItem {
    const ModelData*      model {nullptr};
    const InstanceBuffer* instances {nullptr};
    BoundingBox           bounds;    ///< Around all visible instances, in world space.
    bool                  casts_shadows {true};
    bool                  double_sided {false};
};
