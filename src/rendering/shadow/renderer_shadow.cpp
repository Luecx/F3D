#include "renderer_shadow.h"

#include "../../gldata/gl_state.h"

namespace {

/// Mixes the bytes of a value into a hash (FNV-1a).
template<typename T>
std::uint64_t add_to_hash(std::uint64_t hash, const T& value) {
    const auto* bytes = reinterpret_cast<const unsigned char*>(&value);
    for (std::size_t i = 0; i < sizeof(T); ++i) {
        hash = (hash ^ bytes[i]) * 1099511628211ull;
    }
    return hash;
}

std::uint64_t describe(const RenderScene& scene) {
    std::uint64_t hash = add_to_hash(14695981039346656037ull, scene.materials_revision);
    for (const RenderItem& item : scene.items) {
        if (item.casts_shadows) {
            hash = add_to_hash(add_to_hash(add_to_hash(hash, item.model), item.instances_revision), item.double_sided);
        }
    }
    return hash;
}

}    // namespace

bool RendererShadow::init(const std::filesystem::path& shader_directory) {
    return solid_shader_.init(shader_directory) && foliage_shader_.init(shader_directory, true);
}

void RendererShadow::render(const RenderScene& scene) {
    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    scene_content_ = describe(scene);

    solid_shader_.load_projected_light();
    foliage_shader_.load_projected_light();
    for (const DirectionalLight* light : scene.directional_lights) {
        if (light->shadow_map()) {
            render_face(scene, *light->shadow_map(), 0, light->view_projection());
        }
    }
    for (const SpotLight* light : scene.spot_lights) {
        if (light->shadow_map()) {
            render_face(scene, *light->shadow_map(), 0, light->view_projection());
        }
    }
    for (const PointLight* light : scene.point_lights) {
        if (light->shadow_map()) {
            solid_shader_.load_point_light(light->position(), light->radius);
            foliage_shader_.load_point_light(light->position(), light->radius);
            for (int face = 0; face < PointLight::FACE_COUNT; ++face) {
                render_face(scene, *light->shadow_map(), face, light->view_projection(face));
            }
        }
    }
    foliage_shader_.stop();
}

void RendererShadow::render_face(const RenderScene& scene, ShadowMap& shadow_map, int face, const Mat4f& view_projection) {
    const std::uint64_t content = add_to_hash(scene_content_, view_projection);
    if (shadow_map.content(face) == content) {
        return;
    }
    shadow_map.set_content(face, content);
    shadow_map.begin(face);
    const Frustum frustum(view_projection);

    {
        const ProfilerScope scope(profiler(), "Solid");
        solid_shader_.start();
        solid_shader_.load_view_projection(view_projection);
        draw_solid_shadow_casters(scene, frustum);
    }
    {
        const ProfilerScope scope(profiler(), "Foliage");
        foliage_shader_.start();
        foliage_shader_.load_view_projection(view_projection);
        draw_foliage_shadow_casters(scene, frustum);
    }
}
