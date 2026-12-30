#pragma once

#include "../components/instances.h"
#include "../lighting/reflection.h"
#include "../math/bounding_box.h"
#include "../particles/burning.h"
#include "../resources/model_data.h"
#include "../shield/shield_hits.h"
#include "../views/view.h"

#include <cstdint>
#include <optional>

/** @brief An entity that can be drawn in this frame. Only refers to data owned by the ECS and the resources. */
struct RenderItem {
    const ModelData*      model {nullptr};
    const InstanceBuffer* instances {nullptr};
    std::uint64_t         instances_revision {0};
    BoundingBox           bounds;    ///< Around all visible instances, in world space.
    float                 min_distance {0.0f};
    float                 max_distance {0.0f};
    bool                  in_range {true};    ///< Whether the camera is at the right distance. Shadows ignore it.
    bool                  casts_shadows {true};
    bool                  double_sided {false};
    const Reflection*     reflection {nullptr};
    const ReflectionMap*  reflection_map {nullptr};    ///< What it mirrors, set by the RendererReflection.
    const Burning*        burning {nullptr};
    const ShieldHits*     shield_hits {nullptr};
    const View*           view {nullptr};              ///< What its unlit parts show instead of their material.
    std::optional<Vec4f>  front;                       ///< A portal is invisible unless this plane times the position of the camera is positive.
};
