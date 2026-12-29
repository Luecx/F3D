#include "renderer_light_shafts.h"

#include "../../gldata/gl_state.h"

#include <algorithm>

bool RendererLightShafts::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory) && apply_shader_.init(shader_directory);
}

void RendererLightShafts::render(FBOData& target) {
    FBOData* image = images_.get(std::max(target.width() / 2, 1), std::max(target.height() / 2, 1));
    if (!image) {
        return;
    }
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    {
        const ProfilerScope scope(profiler_, "Compute");
        image->bind();
        shader_.start();
        shader_.load_depth(*target.attachment(GL_DEPTH_ATTACHMENT));
        fullscreen_vao_.draw_fullscreen_triangle();
    }

    {
        const ProfilerScope scope(profiler_, "Apply");
        target.bind();
        GLState::enable_additive_blending();
        apply_shader_.start();
        apply_shader_.load_light_shafts(*image->attachment(GL_COLOR_ATTACHMENT0));
        fullscreen_vao_.draw_fullscreen_triangle();
        apply_shader_.stop();
    }
    GLState::disable_blending();
}
