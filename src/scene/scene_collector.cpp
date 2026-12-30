#include "scene_collector.h"

#include "../components/instances.h"
#include "../components/model_component.h"
#include "../core/config.h"
#include "../logging/logging.h"
#include "../math/transformation.h"
#include "../particles/burning.h"
#include "../particles/fire.h"
#include "../views/display.h"
#include "../views/portal.h"

RenderScene SceneCollector::collect(ecs::ECS& ecs, const Vec3f& viewer) {
    RenderScene scene;
    scene.views = collect_views(ecs, viewer);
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
        item.min_distance  = component.min_distance;
        item.max_distance  = component.max_distance;
        item.casts_shadows = component.casts_shadows;
        item.double_sided  = component.double_sided;
        if (auto* reflection = entity.get<Reflection>()) {
            reflection->update();
            item.reflection = reflection;
        }
        if (auto* burning = entity.get<Burning>()) {
            burning->update(component.model, instances);
            scene.flames.insert(scene.flames.end(), burning->flames().begin(), burning->flames().end());
            item.burning = burning;
        }
        item.shield_hits = entity.get<ShieldHits>();
        if (const auto* display = entity.get<Display>(); display && display->view.id < ecs.entities.size()) {
            item.view = ecs[display->view].get<View>();
        }
        if (const auto* transform = entity.get<Transformation>(); transform && entity.get<Portal>()) {
            const Vec3f normal = transform->global_zaxis();
            item.front         = Vec4f {normal[0], normal[1], normal[2], -normal.dot(transform->global_position())};
        }
        scene.items.push_back(item);
    }
    scene.directional_lights = collect_lights<DirectionalLight>(ecs, config::MAX_DIRECTIONAL_LIGHTS);
    scene.spot_lights        = collect_lights<SpotLight>(ecs, config::MAX_SPOT_LIGHTS);
    scene.point_lights       = collect_lights<PointLight>(ecs, config::MAX_POINT_LIGHTS);
    for (auto& entity : ecs.each<ParticleEmitter, Transformation>()) {
        auto* emitter = entity.get<ParticleEmitter>();
        emitter->update(*entity.get<Transformation>());
        scene.particle_emitters.push_back(emitter);
    }
    for (auto& entity : ecs.each<JetFlame, Transformation>()) {
        auto* flame = entity.get<JetFlame>();
        if (flame->enabled) {
            flame->update(*entity.get<Transformation>());
            scene.jet_flames.push_back(flame);
        }
    }
    for (auto& entity : ecs.each<Fire, Transformation>()) {
        auto* fire = entity.get<Fire>();
        if (fire->enabled) {
            fire->update(*entity.get<Transformation>());
            scene.flames.push_back(fire->flame());
        }
    }
    return scene;
}

std::vector<RenderView> SceneCollector::collect_views(ecs::ECS& ecs, const Vec3f& viewer) {
    std::vector<RenderView> views;
    for (auto& entity : ecs.each<View>()) {
        auto* view = entity.get<View>();
        view->update();
        const auto camera = entity.get<Portal>() ? CameraView::through_portal(ecs, entity.id(), viewer) : CameraView::from_entity(ecs, entity.id(), view->width, view->height);
        if (camera) {
            views.push_back(RenderView {view, *camera});
        }
    }
    return views;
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
