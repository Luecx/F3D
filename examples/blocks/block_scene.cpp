#include "block_scene.h"

#include "block_shapes.h"
#include "crate_fire_system.h"
#include "camera/camera_controller.h"
#include "camera/perspective_camera.h"
#include "components/instances.h"
#include "components/model_component.h"
#include "lighting/directional_light.h"
#include "lighting/light_flicker.h"
#include "lighting/light_flicker_system.h"
#include "lighting/point_light.h"
#include "lighting/reflection.h"
#include "material/ocean_material.h"
#include "material/pbr_material.h"
#include "material/shield_material.h"
#include "material/unlit_material.h"
#include "material/hologram_material.h"
#include "math/compose_transform.h"
#include "math/transformation.h"
#include "hologram_show_system.h"
#include "particle_effects.h"
#include "particles/burning.h"
#include "particles/burning_system.h"
#include "particles/fire.h"
#include "particles/jet_flame.h"
#include "particles/particle_emitter.h"
#include "shield/shield_hit_system.h"
#include "shield/shield_hits.h"
#include "shield_target_system.h"
#include "views/display.h"
#include "views/portal.h"
#include "views/view.h"
#include "whole_car.h"

#include <cmath>
#include <memory>

BlockScene::BlockScene(RendererMaster& renderer)
    : renderer_(renderer) {}

void BlockScene::create() {
    create_light();
    create_sea_surface();
    create_materials();
    create_shapes();
    create_shore();
    create_polished_bodies();
    create_campfires();
    create_burning_crate();
    create_engine();
    create_shields();
    create_hologram();
    create_display();
    create_portals();
}

ecs::EntityID BlockScene::create_camera(const Vec3f& position, const Vec3f& rotation) {
    auto&      ecs = renderer_.ecs();
    const auto id  = ecs.spawn(true);
    ecs[id].assign<Transformation>(position, rotation);
    ecs[id].assign<PerspectiveCamera>();
    ecs[id].get<PerspectiveCamera>()->set_perspective(50.0f, 0.1f, 3000.0f);
    ecs[id].assign<CameraController>();
    ecs[id].get<CameraController>()->move_speed = 10.0f;
    renderer_.set_active_camera(id);
    return id;
}

void BlockScene::create_light() {
    auto&       ecs    = renderer_.ecs();
    const auto  id     = ecs.spawn(true);
    const Vec3f focus  = Vec3f {0.0f, 4.0f, -6.0f};
    const Vec3f to_sun = Vec3f {-0.55f, 0.85f, 0.50f}.normalised();
    ecs[id].assign<Transformation>(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f});
    ecs[id].get<Transformation>()->set_look_at(focus + to_sun * 60.0f, focus);
    ecs[id].assign<DirectionalLight>();
    auto* sun              = ecs[id].get<DirectionalLight>();
    sun->color             = Vec3f {1.0f, 0.94f, 0.84f};
    sun->intensity         = 4.4f;
    sun->shadow_extent     = 30.0f;
    sun->shadow_distance   = 120.0f;
    sun->shadow_resolution = 4096;
    sun->shadow_bias       = 0.0006f;

    Environment environment;
    environment.sky_visible              = true;
    environment.zenith_color             = Vec3f {0.16f, 0.36f, 0.78f};
    environment.horizon_color            = Vec3f {0.62f, 0.77f, 0.92f};
    environment.cloud_cover              = 0.35f;
    environment.ambient_sky              = Vec3f {0.40f, 0.48f, 0.60f};
    environment.ambient_ground           = Vec3f {0.15f, 0.25f, 0.31f};    // light that comes back from the water
    environment.fog_density              = 0.0012f;
    environment.fog_falloff              = 0.02f;
    environment.ambient_occlusion        = 1.0f;
    environment.ambient_occlusion_radius = 1.2f;
    environment.bloom                    = 0.35f;
    environment.bloom_threshold          = 1.0f;
    renderer_.set_environment(environment);
}

void BlockScene::create_sea_surface() {
    auto water = std::make_unique<OceanMaterial>();
    water->set_absorption(Vec3f {0.40f, 0.12f, 0.09f});
    water->set_scatter_color(Vec3f {0.010f, 0.075f, 0.105f});
    water->set_wind_direction(Vec2f {0.8f, 0.6f});
    water->set_wave_height(0.9f);
    water->set_wave_length(17.0f);
    water->set_choppiness(0.85f);
    water->set_ripple_strength(0.06f);
    water->set_foam(0.7f);

    auto&      resources = renderer_.resources();
    auto&      ecs       = renderer_.ecs();
    const auto material  = resources.add_material("Water", std::move(water));
    const auto id        = ecs.spawn(true);
    ecs[id].assign<ModelComponent>(resources.get_model(resources.add_mesh("Sea", create_sea()), {{"Water", material}}), false);
    ecs[id].assign<Instances>();
    ecs[id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f});
}

void BlockScene::create_materials() {
    paints_[Paint::Metal]  = paint_material("metal", 1.0f, 0.32f);
    paints_[Paint::Orange] = paint_material("orange", 0.0f, 0.28f, "plastic_normal");
    paints_[Paint::Teal]   = paint_material("teal", 0.0f, 0.28f, "plastic_normal");

    auto&          resources = renderer_.resources();
    const auto     texture   = [&](const std::string& name, ColorSpace space) { return resources.get_texture(name + ".png", space); };
    ColorComponent glow;
    glow.set_texture(texture("blocks/charcoal_glow", ColorSpace::Srgb));
    ColorComponent coal;
    coal.set_texture(texture("blocks/charcoal", ColorSpace::Srgb));
    auto charcoal = std::make_unique<PbrMaterial>();
    charcoal->set_base_color(coal);
    charcoal->set_emission(glow);
    charcoal->set_normal_map(texture("blocks/charcoal_normal", ColorSpace::Linear));
    charcoal->set_roughness(FloatComponent(0.9f));
    paints_[Paint::Charcoal] = resources.add_material("charcoal", std::move(charcoal));

    ColorComponent rock;
    rock.set_texture(texture("forest/rock_albedo", ColorSpace::Srgb));
    auto stone = std::make_unique<PbrMaterial>();
    stone->set_base_color(rock);
    stone->set_normal_map(texture("forest/rock_normal", ColorSpace::Linear));
    stone->set_roughness(FloatComponent(0.9f));
    paints_[Paint::Stone] = resources.add_material("stone", std::move(stone));

    ColorComponent boards;
    boards.set_texture(texture("wood_albedo", ColorSpace::Srgb));
    auto wood = std::make_unique<PbrMaterial>();
    wood->set_base_color(boards);
    wood->set_normal_map(texture("wood_normal", ColorSpace::Linear));
    wood->set_roughness(FloatComponent(0.7f));
    paints_[Paint::Wood] = resources.add_material("wood", std::move(wood));
}

void BlockScene::create_shapes() {
    // Platform in the middle, its top is at height 4
    add_block(Paint::Metal, {-6.0f, 3.0f, -5.0f}, {12.0f, 1.0f, 10.0f});
    add_block(Paint::Orange, {-5.0f, 4.0f, -4.0f}, {2.0f, 2.0f, 2.0f});
    add_block(Paint::Teal, {-5.0f, 6.0f, -4.0f}, {1.0f, 1.0f, 1.0f});
    add_block(Paint::Orange, {-4.0f, 4.0f, 2.0f}, {1.0f, 1.0f, 1.0f});
    add_block(Paint::Orange, {3.0f, 4.0f, 3.0f}, {2.0f, 1.0f, 1.0f});
    place(add_shape("Arch", create_arch({6.0f, 4.0f, 2.0f}, 1.0f), Paint::Teal), {-1.0f, 4.0f, -4.0f});

    // Ramp to the right. 4 m long and 3 m high makes a slope of exactly 5 m, so its lines end at the edge.
    place(add_shape("Ramp", create_ramp(4.0f, 3.0f, 3.0f, 1.0f), Paint::Orange), {6.0f, 3.0f, -1.0f});
    add_block(Paint::Metal, {10.0f, 6.0f, -4.0f}, {6.0f, 1.0f, 6.0f});
    const auto column = add_shape("Column", create_column(3.0f), Paint::Metal);
    place(column, {11.0f, 7.0f, -3.0f}, {-90.0f, 0.0f, 0.0f});
    place(column, {15.0f, 7.0f, -3.0f}, {-90.0f, 0.0f, 0.0f});
    add_block(Paint::Teal, {10.0f, 10.0f, -4.0f}, {6.0f, 1.0f, 2.0f});

    // Stairs to the left, turned around because they rise towards positive x
    place(add_shape("Stairs", create_stairs(6, 0.5f, 3.0f, 1.0f), Paint::Orange), {-6.0f, 3.0f, 2.0f}, {0.0f, 180.0f, 0.0f});
    add_block(Paint::Metal, {-14.0f, 6.0f, -4.0f}, {5.0f, 1.0f, 7.0f});
    add_block(Paint::Teal, {-14.0f, 7.0f, -4.0f}, {2.0f, 4.0f, 2.0f});
    add_block(Paint::Teal, {-12.0f, 7.0f, -4.0f}, {2.0f, 2.0f, 2.0f});
    add_block(Paint::Orange, {-13.0f, 7.0f, 1.0f}, {1.0f, 1.0f, 1.0f});

    // Single plates that lead to a tower at the back
    add_block(Paint::Orange, {1.0f, 4.0f, -9.0f}, {2.0f, 1.0f, 2.0f});
    add_block(Paint::Orange, {-1.0f, 5.0f, -12.0f}, {2.0f, 1.0f, 2.0f});
    add_block(Paint::Orange, {1.0f, 6.0f, -15.0f}, {2.0f, 1.0f, 2.0f});
    add_block(Paint::Metal, {-4.0f, 6.0f, -23.0f}, {9.0f, 1.0f, 7.0f});
    add_block(Paint::Teal, {-3.0f, 7.0f, -22.0f}, {3.0f, 7.0f, 3.0f});
    add_block(Paint::Orange, {2.0f, 7.0f, -21.0f}, {2.0f, 2.0f, 2.0f});

    // Loose blocks close to the water
    add_block(Paint::Metal, {-10.0f, 1.0f, 6.0f}, {3.0f, 1.0f, 3.0f});
    add_block(Paint::Teal, {8.0f, 1.0f, 5.0f}, {2.0f, 2.0f, 2.0f}, {18.0f, 32.0f, 12.0f});
    add_block(Paint::Orange, {12.0f, 2.0f, 7.0f}, {1.0f, 1.0f, 1.0f}, {-24.0f, 50.0f, 20.0f});
    add_block(Paint::Orange, {-15.0f, 2.0f, 6.0f}, {1.0f, 1.0f, 1.0f}, {30.0f, 15.0f, -22.0f});
    add_block(Paint::Metal, {16.0f, 3.0f, -14.0f}, {4.0f, 4.0f, 4.0f}, {14.0f, 25.0f, -10.0f});
}

void BlockScene::create_shore() {
    // The slope leaves the water in the middle: its top rises from -1.5 to 1.5.
    place(add_shape("Shore", create_ramp(16.0f, 3.0f, 10.0f, 2.0f), Paint::Metal), {-34.0f, -3.5f, 6.0f});
    add_block(Paint::Orange, {-29.0f, -3.0f, 17.5f}, {2.0f, 4.0f, 2.0f});
    place(add_shape("Column", create_column(6.0f), Paint::Teal), {-14.5f, -4.0f, 13.0f}, {-90.0f, 0.0f, 0.0f});
}

void BlockScene::create_polished_bodies() {
    add_polished_body(Paint::Silver, {0.80f, 0.81f, 0.83f}, {1.0f, 5.5f, 1.2f}, {3.0f, 2.6f, 3.0f}, 25.0f);
    add_polished_body(Paint::Gold, {0.94f, 0.70f, 0.32f}, {-2.9f, 5.3f, 0.4f}, {2.2f, 2.2f, 2.2f}, -20.0f);
}

void BlockScene::add_polished_body(Paint paint, const Vec3f& color, const Vec3f& position, const Vec3f& size, float yaw) {
    auto metal = std::make_unique<PbrMaterial>();
    metal->set_base_color(ColorComponent(color));
    metal->set_metallic(FloatComponent(1.0f));
    metal->set_roughness(FloatComponent(0.10f));
    paints_[paint] = renderer_.resources().add_material("polished", std::move(metal));

    const auto body = add_shape("Body", create_body(size), paint);
    place(body, position, {0.0f, yaw, 0.0f});
    renderer_.ecs()[body].assign<Reflection>(ReflectionSource::World);
    renderer_.ecs()[body].get<Reflection>()->resolution = 512;
}

void BlockScene::create_campfires() {
    const Vec3f with_particles {-8.5f, 2.0f, 7.5f};    // on one of the loose plates
    add_fireplace(with_particles);
    add_emitter(campfire_flames(), with_particles + Vec3f {0.0f, 0.2f, 0.0f});

    const Vec3f with_volume {-3.5f, 2.0f, 9.5f};
    add_block(Paint::Metal, {-5.0f, 1.0f, 8.0f}, {3.0f, 1.0f, 3.0f});
    add_fireplace(with_volume);
    auto&      ecs  = renderer_.ecs();
    const auto fire = ecs.spawn(true);
    ecs[fire].assign<Transformation>(with_volume);
    ecs[fire].assign<Fire>();
    ecs[fire].get<Fire>()->lean   = Vec3f {0.15f, 0.0f, 0.08f};
    ecs[fire].get<Fire>()->radius = 0.42f;
    ecs.create_system<LightFlickerSystem>();
}

void BlockScene::add_fireplace(const Vec3f& center) {
    constexpr float DEG_TO_RAD = 3.14159265f / 180.0f;
    const auto      around = [&](float angle, float radius, float height) {
        return center + Vec3f {std::sin(angle * DEG_TO_RAD) * radius, height, std::cos(angle * DEG_TO_RAD) * radius};
    };

    // Burning logs that lean against each other, on a bed of coals
    for (int i = 0; i < 7; ++i) {
        const float variation = std::sin(static_cast<float>(i) * 2.7f);    // from -1 to 1
        const float length    = 0.88f + 0.1f * variation;
        const float radius    = 0.058f + 0.014f * std::cos(static_cast<float>(i) * 4.1f);
        const float angle     = 360.0f / 7.0f * static_cast<float>(i) + 10.0f + 9.0f * variation;
        const Vec3f position  = around(angle, 0.47f + 0.05f * variation, 0.05f);
        const Vec3f rotation {-50.0f - 6.0f * variation, angle + 180.0f + 7.0f * variation, 0.0f};
        place(add_shape("Log", create_log(length, radius, i), Paint::Charcoal), position, rotation);
    }
    const auto coal = add_shape("Coal", create_log(1.0f, 0.35f, 9), Paint::Charcoal);
    for (int i = 0; i < 70; ++i) {
        const float angle = 137.5f * static_cast<float>(i);    // spreads them evenly
        const float size  = 0.075f + 0.03f * std::sin(static_cast<float>(i) * 5.3f);
        place(coal, around(angle, 0.055f * std::sqrt(static_cast<float>(i)), 0.012f), {12.0f * std::sin(static_cast<float>(i)), angle * 3.0f, angle}, {size, size, size});
    }

    std::vector<ecs::EntityID> stones;
    for (int i = 0; i < 4; ++i) {
        stones.push_back(add_shape("Stone", create_stone(i), Paint::Stone));
    }
    for (int i = 0; i < 13; ++i) {
        const float angle     = 360.0f / 13.0f * static_cast<float>(i);
        const float variation = std::sin(static_cast<float>(i) * 3.9f);
        place(stones[static_cast<std::size_t>(i) % stones.size()], around(angle, 0.74f + 0.03f * variation, 0.07f), {0.0f, angle + 25.0f * variation, 0.0f},
              {0.165f + 0.02f * variation, 0.12f - 0.02f * variation, 0.13f});
    }

    add_emitter(campfire_sparks(), center + Vec3f {0.0f, 0.2f, 0.0f});
    add_emitter(campfire_smoke(), center + Vec3f {0.0f, 1.2f, 0.0f});

    auto&      ecs   = renderer_.ecs();
    const auto light = ecs.spawn(true);
    ecs[light].assign<Transformation>(center + Vec3f {0.0f, 0.9f, 0.0f});
    ecs[light].assign<PointLight>();
    ecs[light].get<PointLight>()->color  = Vec3f {1.0f, 0.45f, 0.12f};
    ecs[light].get<PointLight>()->radius = 7.0f;
    ecs[light].assign<LightFlicker>();
    ecs[light].get<LightFlicker>()->intensity = 14.0f;
    ecs[light].get<PointLight>()->intensity   = 14.0f;
}

void BlockScene::create_burning_crate() {
    constexpr float SIZE = 1.3f;
    const Vec3f     position {-8.0f, 2.0f, 13.5f};
    add_block(Paint::Metal, {-9.5f, 1.0f, 12.0f}, {3.0f, 1.0f, 3.0f});

    auto&      ecs   = renderer_.ecs();
    const auto crate = add_shape("Crate", create_crate(SIZE), Paint::Wood);
    place(crate, position, {0.0f, 24.0f, 0.0f});
    ecs[crate].assign<Burning>();
    auto* burning     = ecs[crate].get<Burning>();
    burning->amount   = 0.0f;
    burning->duration = 16.0f;
    burning->start    = Vec3f {0.5f * SIZE, 0.1f * SIZE, 0.5f * SIZE};
    burning->lean     = Vec3f {0.12f, 0.0f, 0.05f};

    const auto light = ecs.spawn(true);
    ecs[light].assign<Transformation>(position + Vec3f {0.3f, SIZE + 0.6f, 0.4f});
    ecs[light].assign<PointLight>();
    ecs[light].get<PointLight>()->color     = Vec3f {1.0f, 0.45f, 0.12f};
    ecs[light].get<PointLight>()->intensity = 0.0f;
    ecs[light].get<PointLight>()->radius    = 9.0f;
    ecs[light].assign<LightFlicker>();
    const auto smoke = add_emitter(campfire_smoke(), position + Vec3f {0.0f, SIZE + 0.9f, 0.0f});
    ecs.create_system<BurningSystem>();
    ecs.create_system<CrateFireSystem>(crate, light, smoke);
}

void BlockScene::create_engine() {
    const Vec3f opening {6.4f, 3.3f, 10.5f};
    const Vec3f along_x {0.0f, 90.0f, 0.0f};    // turns the z axis into the direction of the jet
    add_block(Paint::Metal, {2.0f, 1.0f, 9.0f}, {4.0f, 1.0f, 3.0f});
    add_block(Paint::Orange, {3.5f, 2.0f, 10.0f}, {1.0f, 1.0f, 1.0f});
    place(add_shape("Engine", create_column(2.0f), Paint::Teal), opening - Vec3f {2.8f, 0.0f, 0.0f}, along_x);
    place(add_shape("Nozzle", create_nozzle(0.9f, 0.5f), Paint::Metal), opening, along_x);

    auto&      ecs = renderer_.ecs();
    const auto jet = ecs.spawn(true);
    ecs[jet].assign<Transformation>(opening - Vec3f {0.3f, 0.0f, 0.0f}, along_x);
    ecs[jet].assign<JetFlame>();
    ecs[jet].get<JetFlame>()->length = 5.0f;
    ecs[jet].get<JetFlame>()->radius = 0.42f;
    add_emitter(engine_sparks(), opening, along_x);
    add_emitter(engine_smoke(), opening, along_x);

    const auto light = ecs.spawn(true);
    ecs[light].assign<Transformation>(opening + Vec3f {1.0f, 0.0f, 0.0f});
    ecs[light].assign<PointLight>();
    ecs[light].get<PointLight>()->color     = Vec3f {0.55f, 0.65f, 1.0f};
    ecs[light].get<PointLight>()->intensity = 14.0f;
    ecs[light].get<PointLight>()->radius    = 6.0f;
}

void BlockScene::create_shields() {
    auto& resources = renderer_.resources();
    auto& ecs       = renderer_.ecs();
    auto  glow      = std::make_unique<UnlitMaterial>();
    glow->set_color(ColorComponent(Vec3f {6.0f, 1.6f, 0.3f}));
    const auto bolts = ecs.spawn(true);
    ecs[bolts].assign<ModelComponent>(resources.get_model(resources.add_mesh("Bolt", create_block({0.07f, 0.07f, 0.9f})), {{"Block", resources.add_material("Bolt", std::move(glow))}}), false);
    ecs[bolts].assign<Instances>();
    ecs.create_system<ShieldHitSystem>();

    // Around a car: the same model again, slightly larger
    add_block(Paint::Metal, {4.5f, 1.0f, 15.5f}, {5.0f, 1.0f, 5.0f});
    const Vec3f car_position {7.0f, 2.0f, 18.0f};
    const float car_yaw = 50.0f;
    const auto  car     = ecs.spawn(true);
    ecs[car].assign<ModelComponent>(resources.get_model(resources.add_mesh("Car", create_whole_car()), car_materials()));
    ecs[car].assign<Instances>();
    ecs[car].get<Instances>()->add(car_position, {0.0f, car_yaw, 0.0f});
    auto tight = std::make_unique<ShieldMaterial>();
    tight->set_offset(0.07f);
    tight->set_cell_size(0.20f);
    tight->set_line_width(0.02f);
    tight->set_intensity(1.4f);
    add_shield(create_whole_car(), std::move(tight), bolts, car_position, car_yaw);

    // A body of its own that a plate and a block cut
    add_block(Paint::Metal, {11.0f, 1.0f, 14.5f}, {5.0f, 1.0f, 4.0f});
    add_block(Paint::Orange, {14.2f, 3.0f, 15.6f}, {2.0f, 1.0f, 1.0f});
    auto wide = std::make_unique<ShieldMaterial>();
    wide->set_intensity(1.4f);
    add_shield(create_arch({4.0f, 3.6f, 1.6f}, 1.0f), std::move(wide), bolts, {11.5f, 1.5f, 15.3f}, 0.0f);
}

void BlockScene::add_shield(const MeshGeometry& shape, std::unique_ptr<ShieldMaterial> material, ecs::EntityID bolts, const Vec3f& position, float yaw) {
    auto&      resources = renderer_.resources();
    auto&      ecs       = renderer_.ecs();
    const auto handle    = resources.add_material("Shield", std::move(material));
    const auto shield    = ecs.spawn(true);
    ecs[shield].assign<ModelComponent>(resources.get_model(resources.add_mesh("Shield", shape), everywhere(shape, handle)), false, true);
    ecs[shield].assign<Instances>();
    ecs[shield].get<Instances>()->add(position, {0.0f, yaw, 0.0f});
    ecs[shield].assign<ShieldHits>();
    ecs.create_system<ShieldTargetSystem>(shield, bolts, shape, position, yaw);
}

ModelData::Overrides BlockScene::car_materials() {
    const auto add = [&](const std::string& name, const Vec3f& color, float roughness, float metallic) {
        auto material = std::make_unique<PbrMaterial>();
        material->set_base_color(ColorComponent(color));
        material->set_roughness(FloatComponent(roughness));
        material->set_metallic(FloatComponent(metallic));
        return renderer_.resources().add_material(name, std::move(material));
    };
    return {{"Paint", add("Paint", {0.80f, 0.10f, 0.02f}, 0.22f, 0.15f)}, {"Stripe", add("Stripe", {0.06f, 0.07f, 0.09f}, 0.3f, 0.0f)},
            {"Carbon", add("Carbon", {0.025f, 0.026f, 0.03f}, 0.45f, 0.2f)}, {"Glass", add("Glass", {0.015f, 0.02f, 0.03f}, 0.06f, 0.4f)},
            {"Light", add("Light", {0.5f, 0.02f, 0.02f}, 0.4f, 0.0f)}, {"Rubber", add("Rubber", {0.018f, 0.018f, 0.02f}, 0.85f, 0.0f)},
            {"Rim", add("Rim", {0.72f, 0.73f, 0.76f}, 0.25f, 0.9f)}};
}

ModelData::Overrides BlockScene::everywhere(const MeshGeometry& geometry, const ResourceHandle<MaterialData>& material) {
    ModelData::Overrides materials;
    for (const std::string& slot : geometry.slot_names) {
        materials[slot] = material;
    }
    return materials;
}

void BlockScene::create_hologram() {
    constexpr float SCALE = 0.7f;
    add_block(Paint::Metal, {-3.5f, 1.0f, 15.5f}, {4.0f, 1.0f, 4.0f});
    const Vec3f projector {-1.5f, 2.3f, 17.5f};
    place(add_shape("Projector", create_nozzle(0.3f, 0.45f), Paint::Metal), projector, {-90.0f, 0.0f, 0.0f});

    auto&      resources = renderer_.resources();
    auto&      ecs       = renderer_.ecs();
    auto       hologram  = std::make_unique<HologramMaterial>();
    hologram->set_intensity(1.5f);
    const auto material  = resources.add_material("Hologram", std::move(hologram));
    const auto shape     = create_whole_car();
    const auto car       = ecs.spawn(true);
    ecs[car].assign<ModelComponent>(resources.get_model(resources.add_mesh("Hologram", shape), everywhere(shape, material)), false);
    ecs[car].assign<Instances>();
    const Vec3f position = projector + Vec3f {0.0f, 0.45f, 0.0f};
    ecs[car].get<Instances>()->add(position, {0.0f, 30.0f, 0.0f}, {SCALE, SCALE, SCALE});
    ecs.create_system<HologramShowSystem>(car, position, SCALE);

    const auto light = ecs.spawn(true);
    ecs[light].assign<Transformation>(projector + Vec3f {0.0f, 0.25f, 0.0f});
    ecs[light].assign<PointLight>();
    ecs[light].get<PointLight>()->color     = Vec3f {0.10f, 0.72f, 1.0f};
    ecs[light].get<PointLight>()->intensity = 5.0f;
    ecs[light].get<PointLight>()->radius    = 4.0f;
}

ecs::EntityID BlockScene::add_emitter(const ParticleSettings& settings, const Vec3f& position, const Vec3f& rotation) {
    auto&      ecs = renderer_.ecs();
    const auto id  = ecs.spawn(true);
    ecs[id].assign<Transformation>(position, rotation);
    ecs[id].assign<ParticleEmitter>(settings);
    return id;
}

void BlockScene::create_display() {
    add_block(Paint::Metal, {-31.0f, 3.0f, -10.0f}, {12.0f, 1.0f, 12.0f});
    add_block(Paint::Orange, {-29.0f, 4.0f, -5.0f}, {1.0f, 1.0f, 1.0f});
    add_block(Paint::Teal, {-22.0f, 4.0f, -6.0f}, {1.0f, 2.0f, 1.0f});

    auto&       ecs = renderer_.ecs();
    const Vec3f screen {-25.0f, 7.0f, -9.0f};
    const Vec3f eye {-21.5f, 8.0f, 1.5f};
    const auto  camera = ecs.spawn(true);
    ecs[camera].assign<Transformation>(Transformation::look_at(eye, screen + Vec3f {0.4f, -0.4f, 0.0f}));
    ecs[camera].assign<PerspectiveCamera>();
    ecs[camera].get<PerspectiveCamera>()->set_perspective(50.0f, 0.1f, 3000.0f);
    ecs[camera].assign<View>(1024, 576);

    const auto display = add_panel(Paint::Metal, screen, 0.0f, {8.0f, 4.5f});
    ecs[display].assign<Display>(camera);
}

void BlockScene::create_portals() {
    add_block(Paint::Metal, {20.0f, 3.0f, -3.0f}, {10.0f, 1.0f, 6.0f});
    add_block(Paint::Orange, {24.0f, 4.0f, -2.0f}, {1.0f, 1.0f, 1.0f});
    add_block(Paint::Teal, {26.0f, 4.0f, 1.0f}, {1.0f, 1.0f, 1.0f});

    auto&       ecs = renderer_.ecs();
    const Vec2f size {3.0f, 4.0f};
    const Vec3f positions[] = {{21.0f, 6.5f, 0.0f}, {29.0f, 6.5f, 0.0f}};
    const float yaws[]      = {90.0f, -90.0f};
    const ecs::EntityID portals[] = {add_panel(Paint::Orange, positions[0], yaws[0], size), add_panel(Paint::Teal, positions[1], yaws[1], size)};
    for (int i = 0; i < 2; ++i) {
        auto& portal = ecs[portals[i]];
        portal.assign<Transformation>(positions[i], Vec3f {0.0f, yaws[i], 0.0f});
        portal.assign<Portal>(portals[1 - i], size);
        portal.assign<View>(768, 1024);
        portal.assign<Display>(portals[i]);
    }
}

ecs::EntityID BlockScene::add_panel(Paint paint, const Vec3f& position, float yaw, const Vec2f& size) {
    constexpr float WIDTH = 0.5f;    // of the frame
    const Vec3f     rotation {0.0f, yaw, 0.0f};
    const Mat4f     transform = compose_transform(position, rotation, Vec3f {1.0f, 1.0f, 1.0f});
    const auto      add_part  = [&](const Vec3f& corner, const Vec3f& part_size) {
        const Vec4f world = transform.matmul(Vec4f {corner[0], corner[1], corner[2], 1.0f});
        add_block(paint, Vec3f {world[0], world[1], world[2]}, part_size, rotation);
    };
    const float x = size[0] / 2;
    const float y = size[1] / 2;
    add_part({-x - WIDTH, -y - WIDTH, -0.4f}, {WIDTH, size[1] + 2 * WIDTH, 0.5f});
    add_part({x, -y - WIDTH, -0.4f}, {WIDTH, size[1] + 2 * WIDTH, 0.5f});
    add_part({-x, -y - WIDTH, -0.4f}, {size[0], WIDTH, 0.5f});
    add_part({-x, y, -0.4f}, {size[0], WIDTH, 0.5f});
    add_part({-x, -y, -0.4f}, {size[0], size[1], 0.35f});    // the back

    auto&      resources = renderer_.resources();
    auto&      ecs       = renderer_.ecs();
    const auto material  = resources.add_material("image", std::make_unique<UnlitMaterial>());
    const auto id        = ecs.spawn(true);
    ecs[id].assign<ModelComponent>(resources.get_model(resources.add_mesh("Panel", create_panel(size)), {{"Image", material}}), false);
    ecs[id].assign<Instances>();
    ecs[id].get<Instances>()->add(position, rotation);
    return id;
}

ResourceHandle<MaterialData> BlockScene::paint_material(const std::string& name, float metallic, float roughness, const std::string& normal_map) {
    auto&          resources = renderer_.resources();
    ColorComponent color;
    color.set_texture(resources.get_texture("blocks/" + name + ".png", ColorSpace::Srgb));
    auto material = std::make_unique<PbrMaterial>();
    material->set_base_color(color);
    material->set_roughness(FloatComponent(roughness));
    material->set_metallic(FloatComponent(metallic));
    if (!normal_map.empty()) {
        material->set_normal_map(resources.get_texture("blocks/" + normal_map + ".png", ColorSpace::Linear));
    }
    return resources.add_material(name, std::move(material));
}

ecs::EntityID BlockScene::add_shape(const std::string& name, MeshGeometry geometry, Paint paint) {
    auto&      resources = renderer_.resources();
    auto&      ecs       = renderer_.ecs();
    const auto id        = ecs.spawn(true);
    ecs[id].assign<ModelComponent>(resources.get_model(resources.add_mesh(name, std::move(geometry)), {{"Block", paints_.at(paint)}}));
    ecs[id].assign<Instances>();
    return id;
}

void BlockScene::place(ecs::EntityID shape, const Vec3f& position, const Vec3f& rotation, const Vec3f& scale) {
    renderer_.ecs()[shape].get<Instances>()->add(position, rotation, scale);
}

void BlockScene::add_block(Paint paint, const Vec3f& position, const Vec3f& size, const Vec3f& rotation) {
    const auto key = std::make_pair(paint, std::array<float, 3> {size[0], size[1], size[2]});
    auto       it  = blocks_.find(key);
    if (it == blocks_.end()) {
        it = blocks_.emplace(key, add_shape("Block", create_block(size), paint)).first;
    }
    place(it->second, position, rotation);
}
