#include "scene_renderer.h"

#include "../gldata/gl_state.h"

void SceneRenderer::draw_group(const RenderScene& scene, const Frustum& frustum, ShaderGroup group) {
    for (const RenderItem& item : scene.items) {
        if (item.model->has_group(group) && frustum.intersects(item.bounds)) {
            prepare(item);
            draw_calls_ += item.model->draw(group, item.instances->count());
        }
    }
}

void SceneRenderer::draw_shadow_casters(const RenderScene& scene, const Frustum& frustum) {
    for (const RenderItem& item : scene.items) {
        if (item.casts_shadows && frustum.intersects(item.bounds)) {
            prepare(item);
            item.model->draw_geometry(item.instances->count());
            ++draw_calls_;
        }
    }
}

void SceneRenderer::prepare(const RenderItem& item) {
    GLState::set_face_culling(!item.double_sided);
    item.instances->bind();
}
