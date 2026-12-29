#include "scene_collector.h"

#include "../components/instances.h"
#include "../components/model_component.h"
#include "../core/config.h"
#include "../logging/logging.h"

RenderScene SceneCollector::collect(ecs::ECS& ecs, const Vec3f& camera) {
    RenderScene scene;
    for (auto& entity : ecs.each<ModelComponent, Instances>()) {
        const auto& component = *entity.get<ModelComponent>();
        auto&       instances = *entity.get<Instances>();
        if (!component.model || component.model->state() != ResourceState::Gpu) {
            continue;    // appears as soon as it is loaded
        }
        instances.sync();
        if (instances.buffer()->count() == 0) {
            continue;
        }
        RenderItem item;
        item.model         = component.model.get();
        item.instances     = instances.buffer();
        item.instances_revision = instances.revision();
        item.bounds        = instances.world_bounds(component.model->bounds());
        const float distance = item.bounds.distance(camera);
        item.in_range        = distance >= component.min_distance && distance < component.max_distance;
        if (!item.in_range && !component.casts_shadows) {
            continue;
        }
        item.casts_shadows = component.casts_shadows;
        item.double_sided  = component.double_sided;
        if (auto* reflection = entity.get<Reflection>()) {
            reflection->update();
            item.reflection = reflection;
        }
        scene.items.push_back(item);
    }
    scene.directional_lights = collect_lights<DirectionalLight>(ecs, config::MAX_DIRECTIONAL_LIGHTS);
    scene.spot_lights        = collect_lights<SpotLight>(ecs, config::MAX_SPOT_LIGHTS);
    scene.point_lights       = collect_lights<PointLight>(ecs, config::MAX_POINT_LIGHTS);
    return scene;
}

template<typename Light>
std::vector<Light*> SceneCollector::collect_lights(ecs::ECS& ecs, int limit) {
    std::vector<Light*> lights;
    for (auto& entity : ecs.each<Light, Transformation>()) {
        auto* light = entity.template get<Light>();
        if (!light->enabled) {
            continue;
        }
        if (lights.size() == static_cast<std::size_t>(limit)) {
            if (!warned_about_lights_) {
                logging::log(logging::RENDER, logging::WARNING, "Too many lights of one kind, only the first " + std::to_string(limit) + " are used");
                warned_about_lights_ = true;
            }
            break;
        }
        light->update(*entity.template get<Transformation>());
        lights.push_back(light);
    }
    return lights;
}
