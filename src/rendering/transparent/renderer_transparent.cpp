#include "renderer_transparent.h"

#include "../../gldata/gl_state.h"

bool RendererTransparent::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void RendererTransparent::render(const RenderScene& scene, const Frustum& frustum, FBOData& target) {
    target.bind();
    target.clear_color(0, 0.0f, 0.0f, 0.0f, 0.0f);
    target.clear_color(1, 1.0f, 1.0f, 1.0f, 1.0f);    // everything behind is visible

    GLState::set_depth_test(true);
    GLState::set_depth_write(false);    // hidden by opaque parts, but not by each other
    GLState::enable_oit_blending();

    shader_.start();
    draw_group(scene, frustum, ShaderGroup::Transparent, &shader_);
    shader_.stop();

    GLState::disable_blending();
    GLState::set_depth_write(true);
}
