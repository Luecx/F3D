#include "camera/camera_controller.h"
#include "camera/perspective_camera.h"
#include "components/instances.h"
#include "components/model_component.h"
#include "lighting/directional_light.h"
#include "lighting/point_light.h"
#include "math/transformation.h"
#include "rendering/renderer_master.h"

#include <cmath>

/// Application logic lives in systems, run() calls them every frame.
class CarSystem : public ecs::System {
    public:
    CarSystem(ecs::EntityID entity, InstanceId car)
        : entity_(entity)
        , car_(car) {}

    void process(ecs::ECS* ecs, double delta) override {
        time_ += static_cast<float>(delta);
        (*ecs)[entity_].get<Instances>()->set_transform(car_, Vec3f {3.0f * std::sin(time_), 0.0f, 0.0f});
    }

    private:
    ecs::EntityID entity_;
    InstanceId    car_;
    float         time_ {0.0f};
};

int main() {
    RendererMaster renderer;
    if (!renderer.initialize(1280, 720, "F3D")) {
        return 1;
    }
    auto& resources = renderer.resources();
    auto& scene     = renderer.ecs();

    // Paint, rubber and chrome in one mesh: a single draw call
    auto red_car = resources.get_model("car.obj");

    // The same geometry, only the slot "Paint" gets another material
    auto blue_paint = resources.get_material("paints.mtl", "Blue");
    auto blue_car   = resources.get_model("car.obj", {{"Paint", blue_paint}});

    auto red_id     = scene.spawn(true);
    scene[red_id].assign<ModelComponent>(red_car);
    scene[red_id].assign<Instances>();
    const InstanceId car = scene[red_id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f});
    scene.create_system<CarSystem>(red_id, car);

    auto blue_id = scene.spawn(true);
    scene[blue_id].assign<ModelComponent>(blue_car);
    scene[blue_id].assign<Instances>();
    scene[blue_id].get<Instances>()->add(Vec3f {-4.0f, 0.0f, -4.0f}, Vec3f {0.0f, 30.0f, 0.0f});

    auto ground_id = scene.spawn(true);
    scene[ground_id].assign<ModelComponent>(resources.get_model("ground.obj"));
    scene[ground_id].assign<Instances>();
    scene[ground_id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f});

    // Forest: one entity, 1,000 instances, one draw call
    auto forest_id = scene.spawn(true);
    scene[forest_id].assign<ModelComponent>(resources.get_model("tree.obj"));
    scene[forest_id].assign<Instances>();
    auto*      trees = scene[forest_id].get<Instances>();
    InstanceId last_tree;
    for (int i = 0; i < 1000; ++i) {
        last_tree = trees->add(Vec3f {(i % 40 - 20) * 3.0f, 0.0f, -10.0f - (i / 40) * 3.0f});
    }
    trees->set_visible(last_tree, false);    // hides only this tree

    auto camera_id = scene.spawn(true);
    scene[camera_id].assign<Transformation>(Vec3f {0.0f, 3.0f, 9.0f}, Vec3f {-12.0f, 0.0f, 0.0f});
    scene[camera_id].assign<PerspectiveCamera>();
    scene[camera_id].get<PerspectiveCamera>()->set_perspective(60.0f, 0.1f, 200.0f);
    scene[camera_id].assign<CameraController>();
    renderer.set_active_camera(camera_id);

    auto sun_id = scene.spawn(true);
    scene[sun_id].assign<Transformation>(Vec3f {15.0f, 30.0f, 10.0f}, Vec3f {-55.0f, 40.0f, 0.0f});
    scene[sun_id].assign<DirectionalLight>();
    auto* sun              = scene[sun_id].get<DirectionalLight>();
    sun->color             = Vec3f {1.0f, 0.95f, 0.85f};
    sun->intensity         = 3.0f;
    sun->shadow_extent     = 30.0f;
    sun->shadow_distance   = 100.0f;
    sun->shadow_resolution = 2048;

    auto light_id          = scene.spawn(true);
    scene[light_id].assign<Transformation>(Vec3f {2.0f, 5.0f, 3.0f});
    scene[light_id].assign<PointLight>();
    auto* light          = scene[light_id].get<PointLight>();
    light->color         = Vec3f {1.0f, 0.75f, 0.5f};
    light->intensity     = 8.0f;
    light->radius        = 25.0f;
    light->casts_shadows = true;

    renderer.run();
    return 0;
}
