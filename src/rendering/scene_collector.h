#pragma once

#include "../ecs/ecs.h"
#include "render_scene.h"

/** @brief Turns the entities into a RenderScene and brings their GPU data up to date. */
class SceneCollector {
    public:
    /// @param camera Decides about models that are only visible from certain distances.
    RenderScene collect(ecs::ECS& ecs, const Vec3f& camera);

    private:
    bool warned_about_lights_ {false};

    template<typename Light>
    std::vector<Light*> collect_lights(ecs::ECS& ecs, int limit);
};
