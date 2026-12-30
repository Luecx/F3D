#include "renderer_bloom.h"

#include "../../gldata/gl_state.h"

#include <algorithm>
#include <cstddef>

bool RendererBloom::init(const std::filesystem::path& shader_directory) {
    for (FBOData& level : levels_) {
        level = FBOData(FBOData::Formats {{GL_COLOR_ATTACHMENT0, GL_R11F_G11F_B10F}});
    }
    return bright_shader_.init(shader_directory) && blur_shader_.init(shader_directory);
}

void RendererBloom::render(const FBOData& main, const FBOData& transparent, FBOData& target) {
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    target.bind();
    bright_shader_.start();
    bright_shader_.load_images(*main.attachment(GL_COLOR_ATTACHMENT0), *transparent.attachment(GL_COLOR_ATTACHMENT0), *transparent.attachment(GL_COLOR_ATTACHMENT1));
    fullscreen_vao_.draw_fullscreen_triangle();

    blur_shader_.start();
    const FBOData* larger = &target;
    std::size_t    count  = 0;
    for (FBOData& level : levels_) {
        if (!level.resize(std::max(larger->width() / 2, 1), std::max(larger->height() / 2, 1))) {
            break;
        }
        blur(*larger, false, level);
        larger = &level;
        ++count;
    }
    GLState::enable_additive_blending();
    for (std::size_t i = count; i > 0; --i) {
        blur(levels_[i - 1], true, i > 1 ? levels_[i - 2] : target);
    }
    blur_shader_.stop();
    GLState::disable_blending();
}

void RendererBloom::blur(const FBOData& image, bool enlarge, FBOData& target) {
    target.bind();
    blur_shader_.load_image(*image.attachment(GL_COLOR_ATTACHMENT0), enlarge);
    fullscreen_vao_.draw_fullscreen_triangle();
}
