#include "lit_renderer.h"

#include "../gldata/gl_state.h"

bool LitRenderer::init(const std::filesystem::path& shader_directory) {
    return lit_shader_.init(shader_directory) && terrain_shader_.init(shader_directory) && foliage_shader_.init(shader_directory) && unlit_shader_.init(shader_directory);
}

void LitRenderer::render(const RenderScene& scene, const Frustum& frustum) {
    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    GLState::disable_blending();

    lit_shader_.start();
    draw_group(scene, frustum, ShaderGroup::OpaquePbr);
    foliage_shader_.start();
    draw_group(scene, frustum, ShaderGroup::Foliage);
    terrain_shader_.start();    // expensive, so it comes after most of what covers it
    draw_group(scene, frustum, ShaderGroup::Terrain);
    unlit_shader_.start();
    draw_group(scene, frustum, ShaderGroup::Unlit);
    unlit_shader_.stop();
}
