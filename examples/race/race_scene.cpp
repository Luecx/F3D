#include "race_scene.h"

#include "car_mesh.h"
#include "components/instances.h"
#include "components/model_component.h"
#include "lighting/directional_light.h"
#include "material/foliage_material.h"
#include "material/pbr_material.h"
#include "material/terrain_material.h"
#include "math/compose_transform.h"
#include "math/transformation.h"
#include "pillars.h"
#include "rock_generator.h"
#include "scenery_mesh.h"
#include "tree_generator.h"

#include <cmath>
#include <memory>
#include <vector>

namespace {

constexpr float SHADOW_EXTENT     = 85.0f;
constexpr int   SHADOW_RESOLUTION = 4096;

}    // namespace

RaceScene::RaceScene(MasterRenderer& renderer, const Track& track, const Landscape& landscape)
    : renderer_(renderer)
    , track_(track)
    , landscape_(landscape)
    , to_sun_(Vec3f {-0.50f, 0.72f, 0.48f}.normalised()) {}

void RaceScene::create() {
    create_light();
    create_materials();
    create_track();
    create_ground();
    create_trees();
    create_rocks();
    create_spectators();
    create_curve_signs();
}

CarView RaceScene::create_car() {
    return CarView(renderer_.ecs(), model("Car", create_car_body(), materials_), model("Wheel", create_wheel(), materials_), true);
}

CarView RaceScene::create_ghost() {
    auto material = std::make_unique<PbrMaterial>();
    material->set_base_color(ColorComponent(Vec3f {0.35f, 0.75f, 1.0f}));
    material->set_emission(ColorComponent(Vec3f {0.03f, 0.10f, 0.16f}));
    material->set_transmission(FloatComponent(0.72f));
    const auto           ghost = renderer_.resources().add_material("Ghost", std::move(material));
    ModelData::Overrides all;
    for (const char* slot : {"Paint", "Stripe", "Carbon", "Glass", "Light", "Rubber", "Rim"}) {
        all[slot] = ghost;
    }
    return CarView(renderer_.ecs(), model("Ghost", create_car_body(), all), model("Ghost wheel", create_wheel(), all), false);
}

void RaceScene::move_shadows(const Vec3f& focus) {
    // Only whole pixels of the shadow map, otherwise the edges of all shadows flicker.
    constexpr float DISTANCE = 220.0f;
    constexpr float PIXEL    = 2.0f * SHADOW_EXTENT / static_cast<float>(SHADOW_RESOLUTION);
    const Pose      light    = Pose::looking(Vec3f {0.0f, 0.0f, 0.0f}, -to_sun_, Vec3f {0.0f, 1.0f, 0.0f});
    Vec3f           local    = light.to_local(focus);
    for (int axis = 0; axis < 3; ++axis) {
        const float step = axis == 2 ? 8.0f : PIXEL * 16.0f;
        local[axis]      = std::round(local[axis] / step) * step;
    }
    const Vec3f center = light.to_world(local);
    renderer_.ecs()[sun_].get<Transformation>()->set_look_at(center + to_sun_ * DISTANCE, center);
}

void RaceScene::create_light() {
    auto& ecs = renderer_.ecs();
    sun_      = ecs.spawn(true);
    ecs[sun_].assign<Transformation>();
    ecs[sun_].assign<DirectionalLight>();
    auto* sun              = ecs[sun_].get<DirectionalLight>();
    sun->color             = Vec3f {1.0f, 0.93f, 0.82f};
    sun->intensity         = 6.5f;
    sun->shadow_extent     = SHADOW_EXTENT;
    sun->shadow_distance   = 440.0f;
    sun->shadow_resolution = SHADOW_RESOLUTION;
    sun->shadow_bias       = 0.0005f;
    move_shadows(Vec3f {0.0f, 0.0f, 0.0f});

    Environment environment;
    environment.sky_visible              = true;
    environment.zenith_color             = Vec3f {0.12f, 0.32f, 0.82f};
    environment.horizon_color            = Vec3f {0.55f, 0.72f, 0.92f};
    environment.cloud_cover              = 0.36f;
    environment.ambient_sky              = Vec3f {0.62f, 0.74f, 0.90f};
    environment.ambient_ground           = Vec3f {0.26f, 0.27f, 0.20f};
    environment.fog_density              = 0.0009f;
    environment.fog_falloff              = 0.012f;
    environment.ambient_occlusion        = 1.0f;
    environment.ambient_occlusion_radius = 1.5f;
    renderer_.set_environment(environment);
}

void RaceScene::create_materials() {
    add_material("Asphalt", {1.0f, 1.0f, 1.0f}, 0.82f, 0.0f, "asphalt");
    add_material("Line", {0.82f, 0.82f, 0.80f}, 0.7f);
    add_material("Dark", {0.03f, 0.03f, 0.035f}, 0.7f);
    add_material("KerbA", {0.72f, 0.04f, 0.04f}, 0.6f);
    add_material("KerbB", {0.82f, 0.82f, 0.80f}, 0.6f);
    add_material("Barrier", {0.72f, 0.74f, 0.77f}, 0.55f);
    add_material("Accent", {0.02f, 0.24f, 0.62f}, 0.45f);
    add_material("Concrete", {0.36f, 0.37f, 0.38f}, 0.9f);
    add_material("Post", {0.10f, 0.11f, 0.13f}, 0.45f, 0.6f);
    add_material("Roof", {0.70f, 0.72f, 0.75f}, 0.4f, 0.3f);
    add_material("SeatsA", {0.62f, 0.07f, 0.06f}, 0.8f);
    add_material("SeatsB", {0.07f, 0.20f, 0.55f}, 0.8f);
    add_material("SeatsC", {0.75f, 0.68f, 0.22f}, 0.8f);
    add_material("Skin", {0.52f, 0.33f, 0.22f}, 0.8f);

    add_material("Paint", {0.80f, 0.10f, 0.02f}, 0.22f, 0.15f);
    add_material("Stripe", {0.86f, 0.87f, 0.88f}, 0.3f);
    add_material("Carbon", {0.025f, 0.026f, 0.03f}, 0.45f, 0.2f);
    add_material("Glass", {0.015f, 0.02f, 0.03f}, 0.06f, 0.4f);
    add_material("Rubber", {0.018f, 0.018f, 0.02f}, 0.85f);
    add_material("Rim", {0.72f, 0.73f, 0.76f}, 0.25f, 0.9f);

    auto light = std::make_unique<PbrMaterial>();
    light->set_base_color(ColorComponent(Vec3f {0.5f, 0.02f, 0.02f}));
    light->set_emission(ColorComponent(Vec3f {3.0f, 0.08f, 0.05f}));
    materials_["Light"] = renderer_.resources().add_material("Light", std::move(light));

    auto           boost = std::make_unique<PbrMaterial>();
    ColorComponent color;
    color.set_texture(renderer_.resources().get_texture("race/boost_albedo.png", ColorSpace::Srgb));
    ColorComponent emission;
    emission.set_texture(renderer_.resources().get_texture("race/boost_emission.png", ColorSpace::Srgb));
    boost->set_base_color(color);
    boost->set_emission(emission);
    boost->set_roughness(FloatComponent(0.5f));
    materials_["Boost"] = renderer_.resources().add_material("Boost", std::move(boost));

    const auto layer = [this](const std::string& name) {
        auto& resources = renderer_.resources();
        return TextureLayer {resources.get_texture("forest/" + name + "_albedo.png", ColorSpace::Srgb), resources.get_texture("forest/" + name + "_normal.png", ColorSpace::Linear)};
    };
    auto ground = std::make_unique<TerrainMaterial>();
    ground->set_grass(layer("grass"));
    ground->set_litter(layer("grass"));
    ground->set_rock(layer("rock"));
    ground->set_pebbles(layer("pebbles"));
    ground->set_texture_size(3.2f);
    ground->set_rock_slope(0.34f);
    ground->set_grass_amount(2.0f);    // no litter anywhere, a mix costs twice as much
    materials_["Ground"] = renderer_.resources().add_material("Ground", std::move(ground));
}

void RaceScene::create_track() {
    auto& ecs = renderer_.ecs();
    for (const auto& [kind, piece] : track_.pieces()) {
        if (!piece.shape().has_road) {
            continue;
        }
        const auto id = add_entity(model("Track piece", piece.geometry(), materials_));
        for (const PlacedPiece& placed : track_.placed_pieces()) {
            if (placed.kind == kind) {
                ecs[id].get<Instances>()->add(placed.pose.matrix());
            }
        }
    }

    for (const auto& [kind, texture] : {std::make_pair(PieceKind::Start, "banner_start"), std::make_pair(PieceKind::Checkpoint, "banner_checkpoint"), std::make_pair(PieceKind::Finish, "banner_finish")}) {
        add_material("Banner", {1.0f, 1.0f, 1.0f}, 0.6f, 0.0f, texture);
        const auto id = add_entity(model("Gate", create_gate(), materials_));
        for (const Gate& gate : track_.gates()) {
            if (gate.kind == kind) {
                ecs[id].get<Instances>()->add(gate.pose.matrix());
            }
        }
    }

    const auto pillars = add_entity(model("Pillar", create_pillar(), materials_));
    for (const Mat4f& transform : find_pillars(track_)) {
        ecs[pillars].get<Instances>()->add(transform);
    }
}

void RaceScene::create_ground() {
    constexpr float TILE    = 120.0f;
    constexpr float BORDER  = 360.0f;
    const Vec2f     reach   = landscape_.half_size() + BORDER;
    const Vec2f&    center  = landscape_.center();
    const auto      add_one = [&](float x, float z, float spacing) {
        const auto id = add_entity(model("Ground", create_landscape_tile(landscape_, x, z, TILE, spacing), materials_), false);
        renderer_.ecs()[id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f});
    };
    for (float x = center[0] - reach[0]; x < center[0] + reach[0]; x += TILE) {
        for (float z = center[1] - reach[1]; z < center[1] + reach[1]; z += TILE) {
            add_one(x, z, 6.0f);
        }
    }
}

void RaceScene::create_trees() {
    const auto leaves = [this](const std::string& texture, const Vec3f& translucency) {
        ColorComponent color;
        color.set_texture(renderer_.resources().get_texture("forest/" + texture + ".png", ColorSpace::Srgb));
        auto material = std::make_unique<FoliageMaterial>();
        material->set_color(color);
        material->set_roughness(0.9f);
        material->set_translucency(translucency);
        return renderer_.resources().add_material(texture, std::move(material));
    };
    auto           bark = std::make_unique<PbrMaterial>();
    ColorComponent bark_color;
    bark_color.set_texture(renderer_.resources().get_texture("forest/bark_albedo.png", ColorSpace::Srgb));
    bark->set_base_color(bark_color);
    bark->set_roughness(FloatComponent(0.9f));
    const auto                             bark_material = renderer_.resources().add_material("Bark", std::move(bark));
    const ModelData::Overrides             spruce_materials {{"Bark", bark_material}, {"Leaves", leaves("spruce_branch", Vec3f {0.35f, 0.45f, 0.15f})}};
    const ModelData::Overrides             beech_materials {{"Bark", bark_material}, {"Leaves", leaves("beech_leaves", Vec3f {1.5f, 1.6f, 0.5f})}};

    std::vector<ResourceHandle<ModelData>> spruces;
    std::vector<ResourceHandle<ModelData>> beeches;
    for (std::uint32_t seed = 1; seed <= 2; ++seed) {
        spruces.push_back(model("Spruce", create_spruce(SpruceShape {}, seed, 0.3f), spruce_materials));
        BroadleafShape beech;
        beech.branches  = 18;
        beech.leaf_size = 1.7f;
        beeches.push_back(model("Beech", create_broadleaf(beech, seed, 0.35f), beech_materials));
    }

    // Groups of trees in the meadow and a loose forest on the hills
    std::vector<Vec2f> placed;
    const Vec2f        reach = landscape_.half_size() + 190.0f;
    for (int i = 0; i < 9000 && placed.size() < 1300; ++i) {
        const float x      = landscape_.center()[0] + random_.between(-reach[0], reach[0]);
        const float z      = landscape_.center()[1] + random_.between(-reach[1], reach[1]);
        const float wooded = layered_noise(x * 0.016f + 40.0f, z * 0.016f, 3);
        const bool  hills  = landscape_.distance(x, z) > 12.0f;
        if (wooded < (hills ? 0.47f : 0.64f) || !is_free(x, z, 17.0f)) {
            continue;
        }
        bool crowded = false;
        for (const Vec2f& other : placed) {
            crowded = crowded || std::hypot(other[0] - x, other[1] - z) < 5.5f;
        }
        if (crowded) {
            continue;
        }
        placed.push_back(Vec2f {x, z});
        const float size   = random_.between(0.65f, 1.15f);
        const auto& kinds  = layered_noise(x * 0.012f, z * 0.012f + 90.0f, 2) + random_.between(-0.1f, 0.1f) > 0.5f ? spruces : beeches;
        place(kinds[static_cast<std::size_t>(random_.index(2))], Vec3f {x, landscape_.height(x, z) - 0.1f, z}, Vec3f {0.0f, random_.between(0.0f, 360.0f), 0.0f}, Vec3f {size, size, size}, true);
    }
}

void RaceScene::create_rocks() {
    std::vector<ResourceHandle<ModelData>> rocks;
    for (std::uint32_t seed = 1; seed <= 3; ++seed) {
        rocks.push_back(model("Rock", create_rock(seed, 2), materials_));
    }
    for (int i = 0; i < 260; ++i) {
        const float x    = landscape_.center()[0] + random_.between(-1.0f, 1.0f) * (landscape_.half_size()[0] + 120.0f);
        const float z    = landscape_.center()[1] + random_.between(-1.0f, 1.0f) * (landscape_.half_size()[1] + 120.0f);
        const float size = random_.between(0.4f, 1.6f) * random_.between(0.6f, 1.6f);
        if (is_free(x, z, 16.0f)) {
            place(rocks[static_cast<std::size_t>(random_.index(3))], Vec3f {x, landscape_.height(x, z), z}, Vec3f {0.0f, random_.between(0.0f, 360.0f), 0.0f}, Vec3f {size, size * 0.8f, size}, false);
        }
    }
}

void RaceScene::create_spectators() {
    const auto stands = add_entity(model("Grandstand", create_grandstand(), materials_));
    const auto add    = [&](const Gate& gate, float side, float along) {
        // Looks at the road
        Pose pose     = gate.pose;
        pose.position = gate.pose.to_world(Vec3f {side * 17.0f, 0.0f, along});
        pose.position[1] = 0.0f;
        renderer_.ecs()[stands].get<Instances>()->add(Pose::looking(pose.position, gate.pose.right() * -side, Vec3f {0.0f, 1.0f, 0.0f}).matrix());
    };
    const Gate& start  = track_.gates().front();
    const Gate& finish = track_.gates().back();
    for (const float along : {-20.0f, 11.0f}) {
        add(start, 1.0f, along);
        add(finish, -1.0f, along);
    }
}

void RaceScene::create_curve_signs() {
    auto& ecs = renderer_.ecs();
    add_material("Sign", {1.0f, 1.0f, 1.0f}, 0.6f, 0.0f, "curve_sign");
    const auto left  = add_entity(model("Curve sign", create_curve_sign(true), materials_));
    const auto right = add_entity(model("Curve sign", create_curve_sign(false), materials_));
    for (const PlacedPiece& placed : track_.placed_pieces()) {
        const bool to_left  = placed.kind == PieceKind::CurveLeft || placed.kind == PieceKind::WideCurveLeft;
        const bool to_right = placed.kind == PieceKind::CurveRight || placed.kind == PieceKind::WideCurveRight;
        if (!to_left && !to_right) {
            continue;
        }
        const auto& path = track_.piece(placed.kind).path();
        for (const float part : {0.35f, 0.55f, 0.75f, 0.95f}) {
            const Pose  road     = placed.pose.combined(path[static_cast<std::size_t>(part * static_cast<float>(path.size() - 1))].pose);
            const float side     = to_left ? 1.0f : -1.0f;
            const Vec3f position = road.to_world(Vec3f {side * 9.4f, 0.0f, 0.0f});
            // Turned towards the cars that come
            const Vec3f direction = road.forward() * 0.75f + road.right() * (side * 0.65f);
            ecs[to_left ? left : right].get<Instances>()->add(Pose::looking(position, direction, Vec3f {0.0f, 1.0f, 0.0f}).matrix());
        }
    }
}

void RaceScene::add_material(const std::string& slot, const Vec3f& color, float roughness, float metallic, const std::string& texture) {
    auto&          resources = renderer_.resources();
    auto           material  = std::make_unique<PbrMaterial>();
    ColorComponent base(color);
    if (texture == "asphalt") {
        base.set_texture(resources.get_texture("race/asphalt_albedo.png", ColorSpace::Srgb));
        material->set_normal_map(resources.get_texture("race/asphalt_normal.png", ColorSpace::Linear));
    } else if (!texture.empty()) {
        base.set_texture(resources.get_texture("race/" + texture + ".png", ColorSpace::Srgb));
    }
    material->set_base_color(base);
    material->set_roughness(FloatComponent(roughness));
    material->set_metallic(FloatComponent(metallic));
    materials_[slot] = resources.add_material(slot, std::move(material));
}

ResourceHandle<ModelData> RaceScene::model(const std::string& name, MeshGeometry geometry, const ModelData::Overrides& materials) {
    // Only the materials that the mesh has, the others would be loaded for nothing.
    ModelData::Overrides used;
    for (const std::string& slot : geometry.slot_names) {
        const auto it = materials.find(slot);
        if (it != materials.end()) {
            used.insert(*it);
        }
    }
    auto& resources = renderer_.resources();
    return resources.get_model(resources.add_mesh(name, std::move(geometry)), used);
}

ecs::EntityID RaceScene::add_entity(const ResourceHandle<ModelData>& model, bool casts_shadows, bool double_sided) {
    auto&      ecs = renderer_.ecs();
    const auto id  = ecs.spawn(true);
    ecs[id].assign<ModelComponent>(model, casts_shadows, double_sided);
    ecs[id].assign<Instances>();
    return id;
}

void RaceScene::place(const ResourceHandle<ModelData>& model, const Vec3f& position, const Vec3f& rotation, const Vec3f& scale, bool double_sided) {
    constexpr float CELL = 90.0f;
    const auto      key  = std::make_pair(static_cast<const ModelData*>(model.get()), std::make_pair(static_cast<int>(std::floor(position[0] / CELL)), static_cast<int>(std::floor(position[2] / CELL))));
    auto            it   = cells_.find(key);
    if (it == cells_.end()) {
        it = cells_.emplace(key, add_entity(model, true, double_sided)).first;
    }
    renderer_.ecs()[it->second].get<Instances>()->add(position, rotation, scale);
}

bool RaceScene::is_free(float x, float z, float distance) const {
    if (track_.distance_to(x, z) < distance) {
        return false;
    }
    // The grandstands
    for (const Gate* gate : {&track_.gates().front(), &track_.gates().back()}) {
        if (std::hypot(gate->pose.position[0] - x, gate->pose.position[2] - z) < 48.0f) {
            return false;
        }
    }
    return true;
}
