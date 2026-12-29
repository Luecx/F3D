#include "renderer_ambient_occlusion.h"

#include "../../gldata/gl_state.h"

bool RendererAmbientOcclusion::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory) && blur_shader_.init(shader_directory);
}

void RendererAmbientOcclusion::render(const FBOData& normals, FBOData& target) {
    FBOData* noisy_image = noisy_images_.get(target.width(), target.height());
    if (!noisy_image) {
        target.clear_color(0, 1.0f, 1.0f, 1.0f, 1.0f);    // nothing is hidden
        return;
    }
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    {
        const ProfilerScope scope(profiler_, "Compute");
        noisy_image->bind();
        shader_.start();
        shader_.load_scene(*normals.attachment(GL_DEPTH_ATTACHMENT), *normals.attachment(GL_COLOR_ATTACHMENT0));
        fullscreen_vao_.draw_fullscreen_triangle();
    }

    {
        const ProfilerScope scope(profiler_, "Blur");
        target.bind();
        blur_shader_.start();
        blur_shader_.load_visibility(*noisy_image->attachment(GL_COLOR_ATTACHMENT0));
        fullscreen_vao_.draw_fullscreen_triangle();
        blur_shader_.stop();
    }
}
