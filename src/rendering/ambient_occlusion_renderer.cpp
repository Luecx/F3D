#include "ambient_occlusion_renderer.h"

#include "../gldata/gl_state.h"
#include "../logging/logging.h"

bool AmbientOcclusionRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory) && blur_shader_.init(shader_directory);
}

bool AmbientOcclusionRenderer::resize(int width, int height) {
    if (image_ && width == width_ && height == height_) {
        return true;
    }
    width_            = width;
    height_           = height;
    const auto create = [width, height](GLenum format) {
        auto image = std::make_unique<FBOData>();
        image->attach(GL_COLOR_ATTACHMENT0, std::make_shared<TextureData>(TextureSpecification::render_target(TextureType::TEX_2D, width, height, format)));
        return image;
    };
    noisy_image_ = create(GL_RG32F);
    image_       = create(GL_R8);
    if (!noisy_image_->is_complete() || !image_->is_complete()) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to create the images for the ambient occlusion");
        noisy_image_.reset();
        image_.reset();
        return false;
    }
    return true;
}

void AmbientOcclusionRenderer::render(const FBOData& target) {
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::disable_blending();
    GLState::set_viewport(width_, height_);

    {
        const ProfilerScope scope(profiler_, "Compute");
        noisy_image_->bind();
        shader_.start();
        shader_.load_scene(*target.attachment(GL_DEPTH_ATTACHMENT), *target.attachment(GL_COLOR_ATTACHMENT0));
        fullscreen_vao_.draw_fullscreen_triangle();
    }

    {
        const ProfilerScope scope(profiler_, "Blur");
        image_->bind();
        blur_shader_.start();
        blur_shader_.load_visibility(*noisy_image_->attachment(GL_COLOR_ATTACHMENT0));
        fullscreen_vao_.draw_fullscreen_triangle();
        blur_shader_.stop();
    }
}
