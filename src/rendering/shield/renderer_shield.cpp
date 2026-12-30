#include "renderer_shield.h"

#include "../../gldata/gl_state.h"

bool RendererShield::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    for_reflection_ = for_reflection;
    return shader_.init(shader_directory, for_reflection);
}

void RendererShield::render(const RenderScene& scene, const Frustum& frustum, FBOData& target) {
    if (!is_group_visible(scene, frustum, ShaderGroup::Shield)) {
        return;
    }
    if (for_reflection_) {
        target.bind();
        shader_.start();
    } else {
        FBOData* copy = copies_.get(target.width(), target.height());
        if (!copy) {
            return;
        }
        {
            const ProfilerScope scope(profiler(), "Copy");
            target.copy_to(*copy);
        }
        color_fbo_.share_attachment(GL_COLOR_ATTACHMENT0, target);
        color_fbo_.bind();
        shader_.start();
        shader_.load_scene(*copy->attachment(GL_COLOR_ATTACHMENT0), *target.attachment(GL_DEPTH_ATTACHMENT));
    }
    const ProfilerScope scope(profiler(), "Surface");
    GLState::set_depth_test(for_reflection_);
    GLState::set_depth_write(false);
    GLState::enable_premultiplied_blending();
    draw_group(scene, frustum, ShaderGroup::Shield, &shader_);
    shader_.stop();

    GLState::disable_blending();
    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
}
