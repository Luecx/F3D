#pragma once

#include "../ecs/ecs.h"
#include "render_scene.h"

/** @brief Turns the entities into a RenderScene and brings their GPU data up to date. */
class SceneCollector {
    public:
    /// @param viewer Position of the active camera. Decides what portals show.
    RenderScene collect(ecs::ECS& ecs, const Vec3f& viewer);

    private:
    bool warned_about_lights_ {false};

    static std::vector<RenderView> collect_views(ecs::ECS& ecs, const Vec3f& viewer);

    template<typename Light>
    std::vector<Light*> collect_lights(ecs::ECS& ecs, int limit);
};
