#include "lit_renderer.h"

#include "../gldata/gl_state.h"

bool LitRenderer::init(const std::filesystem::path& shader_directory) {
    return lit_shader_.init(shader_directory) && terrain_shader_.init(shader_directory) && foliage_shader_.init(shader_directory) && unlit_shader_.init(shader_directory);
}

void LitRenderer::render(const RenderScene& scene, const Frustum& frustum, bool depth_exists) {
    GLState::set_depth_test(true);
    GLState::set_depth_write(!depth_exists);
    GLState::set_equal_depth_visible(depth_exists);
    GLState::disable_blending();

    {
        const ProfilerScope scope(profiler(), "PBR");
        lit_shader_.start();
        draw_group(scene, frustum, ShaderGroup::OpaquePbr);
    }
    {
        const ProfilerScope scope(profiler(), "Foliage");
        foliage_shader_.start();
        draw_group(scene, frustum, ShaderGroup::Foliage);
    }
    {
        const ProfilerScope scope(profiler(), "Terrain");
        terrain_shader_.start();    // expensive, so it comes after most of what covers it
        draw_group(scene, frustum, ShaderGroup::Terrain);
    }
    {
        const ProfilerScope scope(profiler(), "Unlit");
        unlit_shader_.start();
        draw_group(scene, frustum, ShaderGroup::Unlit);
    }
    unlit_shader_.stop();

    GLState::set_equal_depth_visible(false);
    GLState::set_depth_write(true);
}
