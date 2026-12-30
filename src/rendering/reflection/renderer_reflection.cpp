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
#include <cstddef>

namespace {

constexpr int SKY_RESOLUTION = 128;    // it has no sharp edges

/// Describes the lights and the environment.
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
    return renderer_sky_.init(shader_directory, true) && renderer_water_.init(shader_directory, true) && renderer_jet_flame_.init(shader_directory, true)
           && renderer_fire_.init(shader_directory, true) && renderer_particles_.init(shader_directory, true)
           && renderer_hologram_.init(shader_directory) && renderer_shield_.init(shader_directory, true);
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
    renderer_hologram_.reset_draw_calls();
    renderer_shield_.reset_draw_calls();

    render_sky(scene, environment, background, time);
    // An image that does not exist yet is replaced by the sky.
    for (RenderItem& item : scene.items) {
        item.reflection_map = nullptr;
        if (item.reflection) {
            const ReflectionMap* map = item.reflection->map();
            item.reflection_map      = map && map->complete() ? map : sky_map_.get();
        }
    }

    for (std::size_t i = 0; i < scene.items.size(); ++i) {
        RenderItem& item = scene.items[i];
        if (!item.reflection || !item.reflection->map()) {
            continue;
        }
        ReflectionMap& map = *item.reflection->map();
        // Without the item itself: an image cannot be read while it is drawn.
        RenderScene    surroundings = scene;
        surroundings.items.erase(surroundings.items.begin() + static_cast<std::ptrdiff_t>(i));
        const Vec3f center = (item.bounds.min() + item.bounds.max()) * 0.5f;
        const int   count  = map.complete() ? std::clamp(item.reflection->faces_per_frame, 1, ReflectionMap::FACE_COUNT) : ReflectionMap::FACE_COUNT;
        render_faces(map, count, surroundings, center, environment, background, time);
        item.reflection_map = &map;
    }
    draw_calls_ = renderer_lit_.draw_calls() + renderer_water_.draw_calls() + renderer_hologram_.draw_calls() + renderer_shield_.draw_calls();
    renderer_lit_.reset_draw_calls();
}

void RendererReflection::render_sky(const RenderScene& scene, const Environment& environment, const Vec3f& background, float time) {
    const std::uint64_t content = add_to_hash(describe_light(scene, environment, background), describe_clouds(environment, time));
    if (sky_map_->complete() && sky_content_ == content) {
        return;
    }
    RenderScene sky;
    sky.directional_lights = scene.directional_lights;
    render_faces(*sky_map_, ReflectionMap::FACE_COUNT, sky, Vec3f {0.0f, 0.0f, 0.0f}, environment, background, time);
    sky_content_ = content;
}

void RendererReflection::render_faces(ReflectionMap& map, int count, const RenderScene& scene, const Vec3f& position, const Environment& environment, const Vec3f& background, float time) {
    constexpr float NEAR_PLANE = 0.05f;
    constexpr float FAR_PLANE  = 5000.0f;

    const auto      views = cube_map_views(position, NEAR_PLANE, FAR_PLANE);
    for (int i = 0; i < count; ++i) {
        CameraView view;
        view.view_projection = views[static_cast<std::size_t>(map.next_face())];
        view.position        = position;
        frame_data_.upload(view, scene, environment, time, false, 0);
        frame_data_.bind();

        const Frustum frustum(view.view_projection);
        FBOData&      framebuffer = map.select_next_face();
        renderer_lit_.render(scene, frustum, background, false, framebuffer);
        if (environment.sky_visible) {
            renderer_sky_.render(framebuffer);
        }
        renderer_water_.render(scene, frustum, framebuffer);
        renderer_fire_.render(scene, framebuffer);
        renderer_jet_flame_.render(scene, framebuffer);
        renderer_particles_.render(scene, position, framebuffer);
        renderer_hologram_.render(scene, frustum, framebuffer);
        renderer_shield_.render(scene, frustum, framebuffer);
    }
    map.update_mipmaps();
}
