#include "renderer_hologram.h"

#include "../../gldata/gl_state.h"

bool RendererHologram::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void RendererHologram::render(const RenderScene& scene, const Frustum& frustum, FBOData& target) {
    if (!is_group_visible(scene, frustum, ShaderGroup::Hologram)) {
        return;
    }
    target.bind();
    shader_.start();
    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    GLState::disable_blending();
    GLState::set_color_write(false);
    draw(scene, frustum);
    GLState::set_color_write(true);

    GLState::set_depth_write(false);
    GLState::set_equal_depth_visible(true);
    GLState::enable_premultiplied_blending();
    draw(scene, frustum);
    shader_.stop();

    GLState::disable_blending();
    GLState::set_equal_depth_visible(false);
    GLState::set_depth_write(true);
}

void RendererHologram::draw(const RenderScene& scene, const Frustum& frustum) {
    for (const int slip : {0, -1, 1}) {
        shader_.load_slip(slip);
        draw_group(scene, frustum, ShaderGroup::Hologram, &shader_);
    }
}
