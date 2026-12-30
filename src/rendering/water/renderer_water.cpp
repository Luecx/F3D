#include "renderer_water.h"

#include "../../gldata/gl_state.h"

#include <algorithm>

bool RendererWater::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    return water_shader_.init(shader_directory, for_reflection) && ocean_shader_.init(shader_directory, for_reflection);
}

void RendererWater::render(const RenderScene& scene, const Frustum& frustum, FBOData& target) {
    FBOData* copy = has_visible_water(scene, frustum) ? copies_.get(target.width(), target.height()) : nullptr;
    if (!copy) {
        return;
    }
    {
        const ProfilerScope scope(profiler(), "Copy");
        target.copy_to(*copy);
    }
    const ProfilerScope scope(profiler(), "Surface");
    target.bind();

    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    GLState::disable_blending();
    draw(scene, frustum, ShaderGroup::Water, water_shader_, *copy);
    draw(scene, frustum, ShaderGroup::Ocean, ocean_shader_, *copy);
}

void RendererWater::draw(const RenderScene& scene, const Frustum& frustum, ShaderGroup group, const WaterShader& shader, const FBOData& copy) {
    shader.start();
    shader.load_scene(*copy.attachment(GL_COLOR_ATTACHMENT0), *copy.attachment(GL_DEPTH_ATTACHMENT));
    draw_group(scene, frustum, group);
    shader.stop();
}

bool RendererWater::has_visible_water(const RenderScene& scene, const Frustum& frustum) {
    return std::any_of(scene.items.begin(), scene.items.end(), [&frustum](const RenderItem& item) {
        return item.in_range && (item.model->has_group(ShaderGroup::Water) || item.model->has_group(ShaderGroup::Ocean)) && frustum.intersects(item.bounds);
    });
}
