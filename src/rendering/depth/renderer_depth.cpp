#include "renderer_depth.h"

#include "../../gldata/gl_state.h"

bool RendererDepth::init(const std::filesystem::path& shader_directory) {
    return solid_shader_.init(shader_directory) && foliage_shader_.init(shader_directory, true);
}

void RendererDepth::render(const RenderScene& scene, const Frustum& frustum, FBOData& target) {
    GLState::set_depth_test(true);
    GLState::set_depth_write(true);    // clearing respects it, too
    GLState::disable_blending();

    target.bind();
    target.clear_color(0, 0.0f, 0.0f, 0.0f, 0.0f);
    target.clear_depth();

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
