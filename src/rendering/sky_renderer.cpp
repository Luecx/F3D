#include "sky_renderer.h"

#include "../gldata/gl_state.h"

bool SkyRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void SkyRenderer::render() {
    GLState::set_depth_test(true);
    GLState::set_depth_write(false);
    GLState::set_equal_depth_visible(true);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    shader_.start();
    fullscreen_vao_.draw_fullscreen_triangle();
    shader_.stop();

    GLState::set_equal_depth_visible(false);
    GLState::set_depth_write(true);
}
