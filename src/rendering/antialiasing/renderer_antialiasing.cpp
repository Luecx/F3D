#include "renderer_antialiasing.h"

#include "../../gldata/gl_state.h"

bool RendererAntialiasing::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void RendererAntialiasing::render(const FBOData& image, FBOData& target) {
    target.bind();
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    shader_.start();
    shader_.load_image(*image.attachment(GL_COLOR_ATTACHMENT0));
    fullscreen_vao_.draw_fullscreen_triangle();
    shader_.stop();
}
