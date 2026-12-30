#include "renderer_fire.h"

#include "../../gldata/gl_state.h"
#include "../../gpu/gpu_fire.h"
#include "../../resources/draw_count.h"

#include <cstdint>
#include <vector>

bool RendererFire::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    for_reflection_ = for_reflection;
    return shader_.init(shader_directory, for_reflection);
}

void RendererFire::render(const RenderScene& scene, FBOData& target) {
    constexpr int SIDES = 6;    // of the box around a fire

    if (scene.fires.empty()) {
        return;
    }
    std::vector<GpuFire> fires;
    for (const Fire* fire : scene.fires) {
        fires.emplace_back(*fire);
    }
    buffer_.set_data(fires, GL_DYNAMIC_DRAW);
    buffer_.bind(FireShader::FIRE_BINDING);

    shader_.start();
    if (for_reflection_) {
        target.bind();
    } else {
        color_fbo_.share_attachment(GL_COLOR_ATTACHMENT0, target);
        color_fbo_.bind();
        shader_.load_scene_depth(*target.attachment(GL_DEPTH_ATTACHMENT));
    }
    GLState::set_depth_test(for_reflection_);
    GLState::set_depth_write(false);
    GLState::set_face_culling(false);
    GLState::enable_premultiplied_blending();

    const int quads = SIDES * static_cast<int>(fires.size());
    vao_.draw_quads(quads);
    profiler_.add(DrawCount {1, 2 * static_cast<std::uint64_t>(quads)});
    shader_.stop();

    GLState::disable_blending();
    GLState::set_depth_write(true);
}
