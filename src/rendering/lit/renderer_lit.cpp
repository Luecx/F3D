#include "renderer_lit.h"

#include "../../gldata/gl_state.h"

bool RendererLit::init(const std::filesystem::path& shader_directory) {
    return lit_shader_.init(shader_directory) && terrain_shader_.init(shader_directory) && foliage_shader_.init(shader_directory) && unlit_shader_.init(shader_directory);
}

void RendererLit::render(const RenderScene& scene, const Frustum& frustum, const Vec3f& background, bool depth_exists, FBOData& target) {
    target.bind();
    target.clear_color(0, background[0], background[1], background[2], 1.0f);
    if (!depth_exists) {
        GLState::set_depth_write(true);    // clearing respects it, too
        target.clear_depth();
    }

    GLState::set_depth_test(true);
    GLState::set_depth_write(!depth_exists);
    GLState::set_equal_depth_visible(depth_exists);
    GLState::disable_blending();

    {
        const ProfilerScope scope(profiler(), "PBR");
        lit_shader_.start();
        draw_group(scene, frustum, ShaderGroup::OpaquePbr, &lit_shader_);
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
        draw_group(scene, frustum, ShaderGroup::Unlit, &unlit_shader_);
    }
    unlit_shader_.stop();

    GLState::set_equal_depth_visible(false);
    GLState::set_depth_write(true);
}
