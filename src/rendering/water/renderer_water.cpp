#include "renderer_water.h"

#include "../../gldata/gl_state.h"

#include <algorithm>

bool RendererWater::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    return shader_.init(shader_directory, for_reflection);
}

void RendererWater::render(const RenderScene& scene, const Frustum& frustum, FBOData& target) {
    if (!has_visible_water(scene, frustum) || !copy_.resize(target.width(), target.height())) {
        return;
    }
    {
        const ProfilerScope scope(profiler(), "Copy");
        target.copy_to(copy_);
    }
    const ProfilerScope scope(profiler(), "Surface");
    target.bind();

    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    GLState::disable_blending();
    shader_.start();
    shader_.load_scene(*copy_.attachment(GL_COLOR_ATTACHMENT0), *copy_.attachment(GL_DEPTH_ATTACHMENT));
    draw_group(scene, frustum, ShaderGroup::Water);
    shader_.stop();
}

bool RendererWater::has_visible_water(const RenderScene& scene, const Frustum& frustum) {
    return std::any_of(scene.items.begin(), scene.items.end(), [&frustum](const RenderItem& item) {
        return item.in_range && item.model->has_group(ShaderGroup::Water) && frustum.intersects(item.bounds);
    });
}
