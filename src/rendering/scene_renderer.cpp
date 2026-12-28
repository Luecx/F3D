#include "scene_renderer.h"

#include "../gldata/gl_state.h"

void SceneRenderer::draw_group(const RenderScene& scene, const Frustum& frustum, ShaderGroup group) {
    for (const RenderItem& item : scene.items) {
        if (item.in_range && item.model->has_group(group) && frustum.intersects(item.bounds)) {
            prepare(item);
            add(item.model->draw(group, item.instances->count()));
        }
    }
}

void SceneRenderer::draw_solid_shadow_casters(const RenderScene& scene, const Frustum& frustum) {
    for (const RenderItem& item : scene.items) {
        if (item.casts_shadows && frustum.intersects(item.bounds)) {
            prepare(item);
            add(item.model->draw_solid_geometry(item.instances->count()));
        }
    }
}

void SceneRenderer::draw_foliage_shadow_casters(const RenderScene& scene, const Frustum& frustum) {
    for (const RenderItem& item : scene.items) {
        if (item.casts_shadows && item.model->has_group(ShaderGroup::Foliage) && frustum.intersects(item.bounds)) {
            prepare(item);
            add(item.model->draw(ShaderGroup::Foliage, item.instances->count()));
        }
    }
}

void SceneRenderer::add(const DrawCount& count) {
    draw_calls_ += count.draw_calls;
    profiler_.add(count);
}

void SceneRenderer::prepare(const RenderItem& item) {
    GLState::set_face_culling(!item.double_sided);
    item.instances->bind();
}
