#include "transparent_renderer.h"

#include "../gldata/gl_state.h"

bool TransparentRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void TransparentRenderer::render(const RenderScene& scene, const Frustum& frustum) {
    GLState::set_depth_test(true);
    GLState::set_depth_write(false);    // hidden by opaque parts, but not by each other
    GLState::enable_oit_blending();

    shader_.start();
    draw_group(scene, frustum, ShaderGroup::Transparent);
    shader_.stop();

    GLState::disable_blending();
    GLState::set_depth_write(true);
}
