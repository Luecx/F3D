#include "renderer_reflection.h"

#include "../../gpu/gpu_directional_light.h"
#include "../../gpu/gpu_environment.h"
#include "../../gpu/gpu_point_light.h"
#include "../../gpu/gpu_spot_light.h"
#include "../../lighting/reflection.h"
#include "../../math/cube_map_views.h"
#include "../common/content_hash.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace {

constexpr int SKY_RESOLUTION = 128;    // it has no sharp edges

/// Describes everything that is the same for all images: the lights and the environment.
std::uint64_t describe_light(const RenderScene& scene, const Environment& environment, const Vec3f& background) {
    std::uint64_t hash = add_to_hash(add_to_hash(EMPTY_HASH, GpuEnvironment(environment)), background);
    for (const DirectionalLight* light : scene.directional_lights) {
        hash = add_to_hash(hash, GpuDirectionalLight(*light));
    }
    for (const SpotLight* light : scene.spot_lights) {
        hash = add_to_hash(hash, GpuSpotLight(*light));
    }
    for (const PointLight* light : scene.point_lights) {
        hash = add_to_hash(hash, GpuPointLight(*light));
    }
    return hash;
}

/// The clouds move so slowly that the sky only needs a new image every few seconds.
std::uint64_t describe_clouds(const Environment& environment, float time) {
    constexpr float INTERVAL = 2.0f;
    const bool      moving   = environment.sky_visible && environment.cloud_cover > 0.0f;
    return add_to_hash(EMPTY_HASH, moving ? std::floor(time / INTERVAL) : 0.0f);
}

}    // namespace

bool RendererReflection::init(const std::filesystem::path& shader_directory) {
    return renderer_sky_.init(shader_directory, true) && renderer_water_.init(shader_directory, true);
}

void RendererReflection::render(RenderScene& scene, const Environment& environment, const Vec3f& background, float time) {
    draw_calls_ = 0;
    if (std::none_of(scene.items.begin(), scene.items.end(), [](const RenderItem& item) { return item.reflection != nullptr; })) {
        return;
    }
    if (!sky_map_) {
        sky_map_ = std::make_unique<ReflectionMap>(SKY_RESOLUTION);
    }
    renderer_lit_.reset_draw_calls();
    renderer_water_.reset_draw_calls();

    // The images show each other without their reflections of the world, otherwise they would never be finished.
    for (RenderItem& item : scene.items) {
        item.reflection_map = item.reflection ? sky_map_.get() : nullptr;
    }

    const std::uint64_t light = describe_light(scene, environment, background);
    std::vector<Target> targets(1);
    targets[0].map                      = sky_map_.get();
    targets[0].scene.directional_lights = scene.directional_lights;
    targets[0].content                  = add_to_hash(light, describe_clouds(environment, time));
    for (std::size_t i = 0; i < scene.items.size(); ++i) {
        if (scene.items[i].reflection && scene.items[i].reflection->map()) {
            targets.push_back(world_target(scene, i, light, time));
        }
    }

    for (const Target& target : targets) {
        if (!target.map->complete()) {
            for (int face = 0; face < ReflectionMap::FACE_COUNT; ++face) {
                render_face(target, face, environment, background, time);
            }
            target.map->update_mipmaps();
        }
    }
    const std::size_t face_count = targets.size() * ReflectionMap::FACE_COUNT;
    for (std::size_t i = 0; i < face_count; ++i) {
        const std::size_t index  = (next_face_ + i) % face_count;
        const Target&     target = targets[index / ReflectionMap::FACE_COUNT];
        const int         face   = static_cast<int>(index % ReflectionMap::FACE_COUNT);
        if (target.map->content(face) != target.content) {
            render_face(target, face, environment, background, time);
            target.map->update_mipmaps();
            next_face_ = index + 1;
            break;
        }
    }

    for (RenderItem& item : scene.items) {
        if (item.reflection && item.reflection->map()) {
            item.reflection_map = item.reflection->map();
        }
    }
    draw_calls_ = renderer_lit_.draw_calls() + renderer_water_.draw_calls();
    renderer_lit_.reset_draw_calls();
}

RendererReflection::Target RendererReflection::world_target(const RenderScene& scene, std::size_t item, std::uint64_t surroundings, float time) {
    const RenderItem& self = scene.items[item];
    Target            target;
    target.map      = self.reflection->map();
    target.position = (self.bounds.min() + self.bounds.max()) * 0.5f;
    target.scene    = scene;
    target.scene.items.erase(target.scene.items.begin() + static_cast<std::ptrdiff_t>(item));

    target.content = add_to_hash(add_to_hash(surroundings, target.position), scene.materials_revision);
    for (const RenderItem& other : target.scene.items) {
        target.content = add_to_hash(add_to_hash(target.content, other.model), other.instances_revision);
        target.content = add_to_hash(add_to_hash(target.content, other.in_range), other.double_sided);
        target.content = add_to_hash(target.content, other.reflection_map);
    }
    if (self.reflection->follows_time) {
        target.content = add_to_hash(target.content, time);
    }
    return target;
}

void RendererReflection::render_face(const Target& target, int face, const Environment& environment, const Vec3f& background, float time) {
    constexpr float NEAR_PLANE = 0.05f;
    constexpr float FAR_PLANE  = 5000.0f;

    CameraView      view;
    view.view_projection = cube_map_views(target.position, NEAR_PLANE, FAR_PLANE)[static_cast<std::size_t>(face)];
    view.position        = target.position;
    frame_data_.upload(view, target.scene, environment, time, false, 0);
    frame_data_.bind();

    const Frustum frustum(view.view_projection);
    FBOData&      framebuffer = target.map->face(face);
    renderer_lit_.render(target.scene, frustum, background, false, framebuffer);
    if (environment.sky_visible) {
        renderer_sky_.render(framebuffer);
    }
    renderer_water_.render(target.scene, frustum, framebuffer);
    target.map->set_content(face, target.content);
}
