#include "shadow_renderer.h"

#include "../gldata/gl_state.h"

bool ShadowRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void ShadowRenderer::render(const RenderScene& scene) {
    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    shader_.start();

    shader_.load_projected_light();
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
            shader_.load_point_light(light->position(), light->radius);
            for (int face = 0; face < PointLight::FACE_COUNT; ++face) {
                render_face(scene, *light->shadow_map(), face, light->view_projection(face));
            }
        }
    }
    shader_.stop();
}

void ShadowRenderer::render_face(const RenderScene& scene, ShadowMap& shadow_map, int face, const Mat4f& view_projection) {
    shadow_map.begin(face);
    shader_.load_view_projection(view_projection);
    draw_shadow_casters(scene, Frustum(view_projection));
}
