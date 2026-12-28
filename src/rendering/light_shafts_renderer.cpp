#include "light_shafts_renderer.h"

#include "../gldata/gl_state.h"
#include "../logging/logging.h"

#include <algorithm>

bool LightShaftsRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory) && apply_shader_.init(shader_directory);
}

void LightShaftsRenderer::render(const FBOData& target) {
    const auto& size = target.attachment(GL_COLOR_ATTACHMENT0)->specification();
    if (!resize(std::max(size.width / 2, 1), std::max(size.height / 2, 1))) {
        return;
    }
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    {
        const ProfilerScope scope(profiler_, "Compute");
        image_->bind();
        GLState::set_viewport(width_, height_);
        shader_.start();
        shader_.load_depth(*target.attachment(GL_DEPTH_ATTACHMENT));
        fullscreen_vao_.draw_fullscreen_triangle();
    }

    {
        const ProfilerScope scope(profiler_, "Apply");
        target.bind();
        GLState::set_viewport(size.width, size.height);
        GLState::enable_additive_blending();
        apply_shader_.start();
        apply_shader_.load_light_shafts(*image_->attachment(GL_COLOR_ATTACHMENT0));
        fullscreen_vao_.draw_fullscreen_triangle();
        apply_shader_.stop();
    }
    GLState::disable_blending();
}

bool LightShaftsRenderer::resize(int width, int height) {
    if (image_ && width == width_ && height == height_) {
        return true;
    }
    width_  = width;
    height_ = height;
    image_  = std::make_unique<FBOData>();
    image_->attach(GL_COLOR_ATTACHMENT0, std::make_shared<TextureData>(TextureSpecification::render_target(TextureType::TEX_2D, width, height, GL_RGBA16F)));
    if (!image_->is_complete()) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to create the image for the light shafts");
        image_.reset();
        return false;
    }
    return true;
}
