#include "renderer_scene.h"

#include "../gldata/gl_state.h"

#include <algorithm>

bool RendererScene::is_visible(const RenderItem& item, const Frustum& frustum, ShaderGroup group) {
    return item.in_range && item.model->has_group(group) && frustum.intersects(item.bounds);
}

void RendererScene::draw_group(const RenderScene& scene, const Frustum& frustum, ShaderGroup group, const SceneShader* shader) {
    for (const RenderItem& item : scene.items) {
        if (is_visible(item, frustum, group)) {
            prepare(item);
            if (shader) {
                shader->load_item(item);
            }
            add(item.model->draw(group, item.instances->count()));
        }
    }
}

bool RendererScene::is_group_visible(const RenderScene& scene, const Frustum& frustum, ShaderGroup group) {
    return std::any_of(scene.items.begin(), scene.items.end(), [&](const RenderItem& item) { return is_visible(item, frustum, group); });
}

void RendererScene::draw_solid_shadow_casters(const RenderScene& scene, const Frustum& frustum) {
    for (const RenderItem& item : scene.items) {
        if (item.casts_shadows && frustum.intersects(item.bounds)) {
            prepare(item);
            add(item.model->draw_solid_geometry(item.instances->count()));
        }
    }
}

void RendererScene::draw_foliage_shadow_casters(const RenderScene& scene, const Frustum& frustum) {
    for (const RenderItem& item : scene.items) {
        if (item.casts_shadows && item.model->has_group(ShaderGroup::Foliage) && frustum.intersects(item.bounds)) {
            prepare(item);
            add(item.model->draw(ShaderGroup::Foliage, item.instances->count()));
        }
    }
}

void RendererScene::add(const DrawCount& count) {
    draw_calls_ += count.draw_calls;
    profiler_.add(count);
}

void RendererScene::prepare(const RenderItem& item) {
    GLState::set_face_culling(!item.double_sided);
    item.instances->bind();
}
