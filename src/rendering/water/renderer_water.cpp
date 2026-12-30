#include "renderer_water.h"

#include "../../gldata/gl_state.h"

bool RendererWater::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    return water_shader_.init(shader_directory, for_reflection) && ocean_shader_.init(shader_directory, for_reflection);
}

void RendererWater::render(const RenderScene& scene, const Frustum& frustum, FBOData& target) {
    const bool visible = is_group_visible(scene, frustum, ShaderGroup::Water) || is_group_visible(scene, frustum, ShaderGroup::Ocean);
    FBOData*   copy    = visible ? copies_.get(target.width(), target.height()) : nullptr;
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
