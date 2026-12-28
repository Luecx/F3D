#include "depth_renderer.h"

#include "../gldata/gl_state.h"

bool DepthRenderer::init(const std::filesystem::path& shader_directory) {
    return solid_shader_.init(shader_directory) && foliage_shader_.init(shader_directory, true);
}

void DepthRenderer::render(const RenderScene& scene, const Frustum& frustum) {
    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    GLState::disable_blending();

    {
        const ProfilerScope scope(profiler(), "Solid");
        solid_shader_.start();
        draw_group(scene, frustum, ShaderGroup::OpaquePbr);
        draw_group(scene, frustum, ShaderGroup::Unlit);
        draw_group(scene, frustum, ShaderGroup::Terrain);
    }
    {
        const ProfilerScope scope(profiler(), "Foliage");
        foliage_shader_.start();
        draw_group(scene, frustum, ShaderGroup::Foliage);
    }
    foliage_shader_.stop();
}
