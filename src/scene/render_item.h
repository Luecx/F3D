#pragma once

#include "../components/instances.h"
#include "../lighting/reflection.h"
#include "../math/bounding_box.h"
#include "../resources/model_data.h"

#include <cstdint>

/** @brief An entity that can be drawn in this frame. Only refers to data owned by the ECS and the resources. */
struct RenderItem {
    const ModelData*      model {nullptr};
    const InstanceBuffer* instances {nullptr};
    std::uint64_t         instances_revision {0};
    BoundingBox           bounds;    ///< Around all visible instances, in world space.
    bool                  in_range {true};    ///< Whether the camera is at the right distance. Shadows ignore it.
    bool                  casts_shadows {true};
    bool                  double_sided {false};
    const Reflection*     reflection {nullptr};
    const ReflectionMap*  reflection_map {nullptr};    ///< What it mirrors, set by the RendererReflection.
};
