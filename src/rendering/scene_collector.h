#pragma once

#include "../ecs/ecs.h"
#include "render_scene.h"

/** @brief Turns the entities into a RenderScene and brings their GPU data up to date. */
class SceneCollector {
    public:
    RenderScene collect(ecs::ECS& ecs);

    private:
    bool warned_about_lights_ {false};

    template<typename Light>
    std::vector<Light*> collect_lights(ecs::ECS& ecs, int limit);
};
