#include "antialiasing_renderer.h"

#include "../gldata/gl_state.h"
#include "../gldata/window_framebuffer.h"
#include "../logging/logging.h"

bool AntialiasingRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

bool AntialiasingRenderer::begin(int width, int height) {
    if (!image_ || width != width_ || height != height_) {
        width_  = width;
        height_ = height;
        image_  = std::make_unique<FBOData>();
        image_->attach(GL_COLOR_ATTACHMENT0, std::make_shared<TextureData>(TextureSpecification::render_target(TextureType::TEX_2D, width, height, GL_RGBA8)));
        if (!image_->is_complete()) {
            logging::log(logging::RENDER, logging::ERROR, "Failed to create the image for the antialiasing");
            image_.reset();
            return false;
        }
    }
    image_->bind();
    return true;
}

void AntialiasingRenderer::present(int window_width, int window_height) {
    WindowFramebuffer::bind();
    GLState::set_viewport(window_width, window_height);
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();

    shader_.start();
    shader_.load_image(*image_->attachment(GL_COLOR_ATTACHMENT0));
    fullscreen_vao_.draw_fullscreen_triangle();
    shader_.stop();
}
