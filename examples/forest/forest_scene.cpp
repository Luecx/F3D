#include "forest_scene.h"

#include "camera/camera_controller.h"
#include "camera/perspective_camera.h"
#include "components/instances.h"
#include "lighting/directional_light.h"
#include "material/foliage_material.h"
#include "material/pbr_material.h"
#include "material/terrain_material.h"
#include "material/water_material.h"
#include "math/compose_transform.h"
#include "math/transformation.h"
#include "plant_generator.h"
#include "rock_generator.h"
#include "tree_generator.h"
#include "valley_mesh.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

namespace {

constexpr float FAR = std::numeric_limits<float>::infinity();

}    // namespace

ForestScene::ForestScene(RendererMaster& renderer)
    : renderer_(renderer) {}

void ForestScene::create() {
    create_light();
    create_materials();
    create_valley();
    create_rocks();
    create_trees();
    create_undergrowth();
}

ecs::EntityID ForestScene::create_camera(const Vec3f& position, const Vec3f& rotation) {
    auto&      ecs = renderer_.ecs();
    const auto id  = ecs.spawn(true);
    ecs[id].assign<Transformation>(position, rotation);
    ecs[id].assign<PerspectiveCamera>();
    ecs[id].get<PerspectiveCamera>()->set_perspective(50.0f, 0.1f, 500.0f);
    ecs[id].assign<CameraController>();
    renderer_.set_active_camera(id);
    return id;
}

void ForestScene::create_light() {
    auto&      ecs = renderer_.ecs();
    const auto id  = ecs.spawn(true);
    // Low sun in front of the camera: it shines through the leaves and onto the water.
    ecs[id].assign<Transformation>(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f});
    const Vec3f to_sun = Vec3f {0.55f, 0.62f, -0.75f}.normalised();
    const Vec3f focus {0.0f, 0.0f, -22.0f};
    ecs[id].get<Transformation>()->set_look_at(focus + to_sun * 100.0f, focus);
    ecs[id].assign<DirectionalLight>();
    auto* sun              = ecs[id].get<DirectionalLight>();
    sun->color             = Vec3f {1.0f, 0.86f, 0.66f};
    sun->intensity         = 9.0f;
    sun->shadow_extent     = 62.0f;
    sun->shadow_distance   = 200.0f;
    sun->shadow_resolution = 4096;
    sun->shadow_bias       = 0.0006f;

    Environment environment;
    environment.sky_visible    = true;
    environment.zenith_color   = Vec3f {0.13f, 0.32f, 0.80f};
    environment.horizon_color  = Vec3f {0.46f, 0.65f, 0.90f};
    environment.cloud_cover    = 0.34f;
    environment.ambient_sky    = Vec3f {0.62f, 0.74f, 0.88f};
    environment.ambient_ground = Vec3f {0.24f, 0.25f, 0.15f};
    environment.fog_density    = 0.0026f;
    environment.fog_falloff    = 0.05f;
    environment.light_shafts   = 3.2f;
    environment.exposure       = 0.95f;
    environment.ambient_occlusion        = 1.0f;
    environment.ambient_occlusion_radius = 1.2f;
    renderer_.set_environment(environment);
}

void ForestScene::create_materials() {
    auto& resources = renderer_.resources();

    auto  ground    = std::make_unique<TerrainMaterial>();
    ground->set_grass(texture_layer("grass"));
    ground->set_litter(texture_layer("litter"));
    ground->set_rock(texture_layer("rock"));
    ground->set_pebbles(texture_layer("pebbles"));
    ground->set_water_level(RiverValley::WATER_LEVEL);
    ground->set_texture_size(2.4f);
    ground->set_shore_height(0.38f);
    ground->set_rock_slope(0.42f);
    ground->set_grass_amount(0.52f);
    ground_ = resources.add_material("Ground", std::move(ground));

    // Rocks use the same shader: bare at the sides, moss on top and wet at the water
    auto rock = std::make_unique<TerrainMaterial>();
    rock->set_grass(texture_layer("grass"));
    rock->set_litter(texture_layer("rock"));
    rock->set_rock(texture_layer("rock"));
    rock->set_pebbles(texture_layer("rock"));
    rock->set_water_level(RiverValley::WATER_LEVEL);
    rock->set_texture_size(1.7f);
    rock->set_shore_height(0.30f);
    rock->set_rock_slope(0.24f);
    rock->set_grass_amount(0.60f);
    rock_      = resources.add_material("Rock", std::move(rock));

    auto water = std::make_unique<WaterMaterial>();
    water->set_absorption(Vec3f {0.46f, 0.17f, 0.19f});
    water->set_scatter_color(Vec3f {0.012f, 0.036f, 0.026f});
    water->set_wave_strength(0.095f);
    water->set_wave_length(1.9f);
    water->set_flow_speed(0.75f);
    water->set_foam(0.45f);
    water_ = resources.add_material("Water", std::move(water));
}

void ForestScene::create_valley() {
    auto&           ecs       = renderer_.ecs();
    constexpr float TILE      = 44.0f;
    const auto      add_model = [&](const ResourceHandle<ModelData>& model, bool casts_shadows) {
        const auto id = ecs.spawn(true);
        ecs[id].assign<ModelComponent>(model, casts_shadows);
        ecs[id].assign<Instances>();
        ecs[id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f});
    };
    for (float x = -RiverValley::EXTENT; x < RiverValley::EXTENT; x += TILE) {
        for (float z = -RiverValley::EXTENT; z < RiverValley::EXTENT; z += TILE) {
            const float river   = std::abs(x + TILE / 2 - valley_.center(z + TILE / 2));
            const float spacing = river < 45.0f ? 0.5f : 2.0f;
            add_model(model("Ground", create_ground(valley_, x, z, TILE, spacing), {{"Ground", ground_}}), true);
        }
    }
    add_model(model("River", create_water(valley_), {{"Water", water_}}), false);
}

void ForestScene::create_rocks() {
    std::vector<Kind> rocks;
    for (std::uint32_t seed = 1; seed <= 5; ++seed) {
        rocks.push_back(Kind {model("Rock", create_rock(seed, 4), {{"Ground", rock_}}), model("Rock", create_rock(seed, 2), {{"Ground", rock_}}), 30.0f, FAR, true, false, 24.0f});
    }
    const auto add_rock = [&](float x, float z, float size, float sink) {
        const Vec3f position = valley_.ground(x, z) - Vec3f {0.0f, size * sink, 0.0f};
        const Vec3f rotation {random_.between(-14.0f, 14.0f), random_.between(0.0f, 360.0f), random_.between(-14.0f, 14.0f)};
        place(rocks[static_cast<std::size_t>(random_.index(5))], position, rotation, Vec3f {size, size, size} * random_.between(0.9f, 1.1f));
    };
    // Groups at the shore: a large rock with smaller ones around it
    for (float z = -150.0f; z < 60.0f; z += random_.between(1.5f, 5.0f)) {
        const float side  = random_.next() < 0.5f ? -1.0f : 1.0f;
        const float x     = valley_.center(z) + side * (valley_.half_width(z) + random_.between(-1.6f, 1.4f));
        const float size  = random_.between(0.45f, 1.0f) * random_.between(0.8f, 1.5f);
        const int   count = 2 + random_.index(6);
        add_rock(x, z, size, -0.05f);
        for (int i = 0; i < count; ++i) {
            const float angle    = random_.between(0.0f, 6.28f);
            const float distance = size * random_.between(1.0f, 2.6f);
            add_rock(x + distance * std::cos(angle), z + distance * std::sin(angle), size * random_.between(0.14f, 0.45f), 0.25f);
        }
    }
    // A few in the middle of the river
    for (float z = -120.0f; z < 30.0f; z += random_.between(9.0f, 22.0f)) {
        add_rock(valley_.center(z) + random_.between(-2.8f, 2.8f), z, random_.between(1.0f, 1.6f), -0.55f);
    }
    for (int i = 0; i < 220; ++i) {
        const float x = random_.between(-90.0f, 90.0f);
        const float z = random_.between(-140.0f, 50.0f);
        if (valley_.shore_distance(x, z) > 3.0f) {
            add_rock(x, z, random_.between(0.2f, 1.3f) * random_.between(0.5f, 1.0f), 0.3f);
        }
    }
}

void ForestScene::create_trees() {
    const auto spruce_bark   = bark("bark", 0.9f);
    const auto birch_bark    = bark("birch_bark", 0.7f);
    const auto spruce_leaves = leaves("spruce_branch", Vec3f {0.35f, 0.45f, 0.15f});
    const auto beech_leaves  = leaves("beech_leaves", Vec3f {1.5f, 1.6f, 0.5f});
    const auto birch_leaves  = leaves("birch_leaves", Vec3f {1.4f, 1.4f, 0.45f});

    std::vector<Kind> spruces;
    std::vector<Kind> beeches;
    std::vector<Kind> birches;
    const auto        add_kind = [&](std::vector<Kind>& kinds, MeshGeometry detailed, MeshGeometry simple, const ModelData::Overrides& materials) {
        kinds.push_back(Kind {model("Tree", std::move(detailed), materials), model("Distant tree", std::move(simple), materials), 38.0f, FAR, true, true, 22.0f});
    };
    for (std::uint32_t seed = 1; seed <= 3; ++seed) {
        Random      random(seed + 70);
        SpruceShape spruce;
        spruce.height        = random.between(17.0f, 23.0f);
        spruce.branch_length = random.between(2.7f, 3.5f);
        add_kind(spruces, create_spruce(spruce, seed, 1.0f), create_spruce(spruce, seed, 0.35f), {{"Bark", spruce_bark}, {"Leaves", spruce_leaves}});

        BroadleafShape beech;
        beech.height       = random.between(13.0f, 17.0f);
        beech.trunk_radius = random.between(0.24f, 0.36f);
        beech.branches     = 21;
        beech.branch_length = random.between(4.4f, 5.4f);
        beech.leaves_per_branch = 12;
        beech.leaf_size    = 1.65f;
        add_kind(beeches, create_broadleaf(beech, seed, 1.0f), create_broadleaf(beech, seed, 0.4f), {{"Bark", spruce_bark}, {"Leaves", beech_leaves}});

        BroadleafShape birch;
        birch.height            = random.between(11.0f, 14.0f);
        birch.trunk_radius      = random.between(0.13f, 0.18f);
        birch.crown_start       = 0.30f;
        birch.branch_length     = random.between(2.5f, 3.1f);
        birch.branch_angle      = 42.0f;
        birch.droop             = 0.75f;
        birch.branches          = 24;
        birch.leaves_per_branch = 9;
        birch.leaf_size         = 1.15f;
        add_kind(birches, create_broadleaf(birch, seed + 20, 1.0f), create_broadleaf(birch, seed + 20, 0.4f), {{"Bark", birch_bark}, {"Leaves", birch_leaves}});
    }

    constexpr int ATTEMPTS = 14000;
    for (int i = 0; i < ATTEMPTS; ++i) {
        const float x     = random_.between(-RiverValley::EXTENT + 4.0f, RiverValley::EXTENT - 4.0f);
        const float z     = random_.between(-RiverValley::EXTENT + 4.0f, 90.0f);
        const float shore = valley_.shore_distance(x, z);
        if (shore < 2.6f || layered_noise(x * 0.05f, z * 0.05f + 30.0f, 2) > 0.66f) {
            continue;    // river or clearing
        }
        // Birches like the light at the river, spruces grow higher up.
        const float   mix    = layered_noise(x * 0.03f + 200.0f, z * 0.03f, 2) + random_.between(-0.14f, 0.14f);
        const bool    birch  = shore < 11.0f ? random_.next() < 0.55f : random_.next() < 0.05f;
        const bool    spruce = !birch && mix + std::min(shore, 60.0f) * 0.004f > 0.52f;
        const float   radius = birch ? 1.5f : (spruce ? 1.9f : 2.7f);
        const bool    free   = std::none_of(trunks_.begin(), trunks_.end(), [&](const Vec3f& other) { return std::hypot(other[0] - x, other[2] - z) < other[1] + radius; });
        if (!free) {
            continue;
        }
        trunks_.push_back(Vec3f {x, radius, z});
        const auto& kinds = birch ? birches : (spruce ? spruces : beeches);
        const float size  = random_.between(0.72f, 1.18f);
        place(kinds[static_cast<std::size_t>(random_.index(3))],
              valley_.ground(x, z),
              Vec3f {random_.between(-2.5f, 2.5f), random_.between(0.0f, 360.0f), random_.between(-2.5f, 2.5f)},
              Vec3f {size, size * random_.between(0.92f, 1.1f), size},
              random_tint(0.16f));
    }
}

void ForestScene::create_undergrowth() {
    const auto        grass_material  = blades(Vec3f {0.17f, 0.29f, 0.06f}, Vec3f {1.5f, 1.5f, 0.5f});
    const auto        reed_material   = blades(Vec3f {0.24f, 0.33f, 0.09f}, Vec3f {1.4f, 1.3f, 0.5f});
    const auto        fern_material   = leaves("fern", Vec3f {1.5f, 1.6f, 0.5f});
    const auto        bush_material   = leaves("beech_leaves", Vec3f {1.4f, 1.5f, 0.5f});
    const auto        white_petals    = blades(Vec3f {0.80f, 0.80f, 0.74f}, Vec3f {0.8f, 0.8f, 0.7f});
    const auto        violet_petals   = blades(Vec3f {0.36f, 0.20f, 0.62f}, Vec3f {0.8f, 0.6f, 1.0f});

    std::vector<Kind> grasses;
    std::vector<Kind> reeds;
    std::vector<Kind> ferns;
    std::vector<Kind> bushes;
    std::vector<Kind> flowers;
    for (std::uint32_t seed = 1; seed <= 3; ++seed) {
        const auto small = [&](const std::string& name, MeshGeometry geometry, const ModelData::Overrides& materials, float max_distance, bool shadows) {
            return Kind {model(name, std::move(geometry), materials), {}, max_distance, max_distance, shadows, true, 9.0f};
        };
        grasses.push_back(small("Grass", create_grass(seed, 46, 0.34f, 0.42f, 0.013f), {{"Leaves", grass_material}}, 34.0f, false));
        reeds.push_back(small("Reed", create_grass(seed + 10, 30, 1.05f, 0.26f, 0.021f), {{"Leaves", reed_material}}, 70.0f, true));
        ferns.push_back(small("Fern", create_fern(seed, 11, 0.95f), {{"Leaves", fern_material}}, 60.0f, true));
        bushes.push_back(small("Bush", create_bush(seed, 34, 1.25f), {{"Leaves", bush_material}}, 110.0f, true));
        flowers.push_back(small("Flowers", create_flowers(seed, 11, 0.36f, 0.5f), {{"Leaves", grass_material}, {"Petals", seed == 2 ? violet_petals : white_petals}}, 30.0f, false));
    }

    const auto scatter = [&](const std::vector<Kind>& kinds, const Vec3f& position, float size, float tint) {
        const Vec3f normal = valley_.normal(position[0], position[2]);
        // Lean with the slope, otherwise wide plants float on one side.
        const Vec3f rotation {std::atan2(normal[2], normal[1]) * 57.3f, 0.0f, -std::atan2(normal[0], normal[1]) * 57.3f};
        Mat4f       transform = compose_transform(position, rotation, Vec3f {1.0f, 1.0f, 1.0f});
        const Mat4f turn      = compose_transform(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, random_.between(0.0f, 360.0f), 0.0f}, Vec3f {size, size, size});
        place(kinds[static_cast<std::size_t>(random_.index(3))], position, transform.matmul(turn), random_tint(tint));
    };

    // The area where the camera starts and what it can see
    for (int i = 0; i < 60000; ++i) {
        const float x      = random_.between(-46.0f, 46.0f);
        const float z      = random_.between(-85.0f, 26.0f);
        const float shore  = valley_.shore_distance(x, z);
        const Vec3f ground = valley_.ground(x, z);
        const float above  = ground[1] - RiverValley::WATER_LEVEL;
        if (above < 0.0f) {
            continue;
        }
        const float patch = layered_noise(x * 0.12f + 9.0f, z * 0.12f, 3);
        if (above > 0.30f && i % 4 != 0) {
            const float light = std::clamp(1.25f - shore * 0.05f, 0.25f, 1.0f);    // less grass in the dark forest
            if (patch * light > 0.27f + random_.between(-0.08f, 0.08f)) {
                scatter(grasses, ground, random_.between(0.65f, 1.35f) * (0.6f + 0.6f * patch), 0.22f);
            }
        } else if (above > 0.45f && i % 24 == 0 && shore > 2.0f && patch < 0.62f) {
            scatter(ferns, ground, random_.between(0.6f, 1.25f), 0.2f);
        } else if (above > 0.5f && i % 160 == 4) {
            scatter(bushes, ground, random_.between(0.6f, 1.3f), 0.2f);
        } else if (above > 0.35f && i % 32 == 8 && shore < 14.0f && patch > 0.5f) {
            scatter(flowers, ground, random_.between(0.8f, 1.2f), 0.1f);
        }
    }
    // Reeds stand in groups in shallow water.
    for (int i = 0; i < 26000; ++i) {
        const float x      = random_.between(-40.0f, 40.0f);
        const float z      = random_.between(-110.0f, 26.0f);
        const Vec3f ground = valley_.ground(x, z);
        if (ground[1] > -0.28f && ground[1] < 0.16f && layered_noise(x * 0.22f + 70.0f, z * 0.22f, 2) > 0.60f) {
            scatter(reeds, ground, random_.between(0.6f, 1.3f), 0.2f);
        }
    }
}

TextureLayer ForestScene::texture_layer(const std::string& name) {
    auto& resources = renderer_.resources();
    return TextureLayer {resources.get_texture("forest/" + name + "_albedo.png", ColorSpace::Srgb), resources.get_texture("forest/" + name + "_normal.png", ColorSpace::Linear)};
}

ResourceHandle<MaterialData> ForestScene::bark(const std::string& name, float roughness) {
    const TextureLayer textures = texture_layer(name);
    auto               material = std::make_unique<PbrMaterial>();
    ColorComponent     color;
    color.set_texture(textures.albedo);
    material->set_base_color(color);
    material->set_normal_map(textures.normal);
    material->set_roughness(FloatComponent(roughness));
    return renderer_.resources().add_material(name, std::move(material));
}

ResourceHandle<MaterialData> ForestScene::leaves(const std::string& texture, const Vec3f& translucency) {
    ColorComponent color;
    color.set_texture(renderer_.resources().get_texture("forest/" + texture + ".png", ColorSpace::Srgb));
    auto material = std::make_unique<FoliageMaterial>();
    material->set_color(color);
    // The normals follow the crown and not the single leaf. Shiny leaves would make whole parts of it gray.
    material->set_roughness(0.9f);
    material->set_translucency(translucency);
    return renderer_.resources().add_material(texture, std::move(material));
}

ResourceHandle<MaterialData> ForestScene::blades(const Vec3f& color, const Vec3f& translucency) {
    auto material = std::make_unique<FoliageMaterial>();
    material->set_color(ColorComponent(color));
    material->set_translucency(translucency);
    return renderer_.resources().add_material("Blades", std::move(material));
}

ResourceHandle<ModelData> ForestScene::model(const std::string& name, MeshGeometry geometry, const ModelData::Overrides& materials) {
    auto& resources = renderer_.resources();
    return resources.get_model(resources.add_mesh(name, std::move(geometry)), materials);
}

void ForestScene::place(const Kind& kind, const Vec3f& position, const Vec3f& rotation, const Vec3f& scale, const Vec4f& custom) {
    place(kind, position, compose_transform(position, rotation, scale), custom);
}

void ForestScene::place(const Kind& kind, const Vec3f& position, const Mat4f& transform, const Vec4f& custom) {
    auto&      ecs = renderer_.ecs();
    const int  x   = static_cast<int>(std::floor(position[0] / kind.cell_size));
    const int  z   = static_cast<int>(std::floor(position[2] / kind.cell_size));
    const auto add = [&](const ResourceHandle<ModelData>& model, float min_distance, float max_distance) {
        auto* instances = ecs[cell_entity(model, kind, x, z, min_distance, max_distance)].get<Instances>();
        instances->set_custom(instances->add(transform), custom);
    };
    add(kind.detailed, 0.0f, kind.switch_distance);
    if (kind.simple) {
        add(kind.simple, kind.switch_distance, kind.max_distance);
    }
}

ecs::EntityID ForestScene::cell_entity(const ResourceHandle<ModelData>& model, const Kind& kind, int x, int z, float min_distance, float max_distance) {
    const auto key = std::make_pair(static_cast<const ModelData*>(model.get()), std::make_pair(x, z));
    const auto it  = cells_.find(key);
    if (it != cells_.end()) {
        return it->second;
    }
    auto&      ecs = renderer_.ecs();
    const auto id  = ecs.spawn(true);
    ecs[id].assign<ModelComponent>(model, kind.casts_shadows && min_distance == 0.0f, kind.double_sided);
    ecs[id].get<ModelComponent>()->min_distance = min_distance;
    ecs[id].get<ModelComponent>()->max_distance = max_distance;
    ecs[id].assign<Instances>();
    cells_.emplace(key, id);
    return id;
}

Vec4f ForestScene::random_tint(float strength) {
    const float brightness = random_.between(-strength, strength);
    const float warmth     = random_.between(-strength, strength) * 0.8f;
    return Vec4f {brightness + warmth, brightness, brightness - warmth * 0.5f, 0.0f};
}
