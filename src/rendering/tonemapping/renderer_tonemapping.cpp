#include "renderer_tonemapping.h"

#include "../../gldata/gl_state.h"

bool RendererTonemapping::init(const std::filesystem::path& shader_directory, bool for_view) {
    return shader_.init(shader_directory, for_view);
}

void RendererTonemapping::render(const FBOData& main, const FBOData& transparent, FBOData& target) {
    target.bind();
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    shader_.start();
    shader_.load_images(*main.attachment(GL_COLOR_ATTACHMENT0), *transparent.attachment(GL_COLOR_ATTACHMENT0), *transparent.attachment(GL_COLOR_ATTACHMENT1));
    fullscreen_vao_.draw_fullscreen_triangle();
    shader_.stop();
}
