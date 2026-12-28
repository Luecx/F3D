#include "oit_renderer.h"

#include "../gldata/gl_state.h"
#include "../logging/logging.h"

namespace {

constexpr GLenum  COLOR        = GL_COLOR_ATTACHMENT0;
constexpr GLenum  ACCUMULATION = GL_COLOR_ATTACHMENT0;
constexpr GLenum  REVEALAGE    = GL_COLOR_ATTACHMENT1;

TextureData::SPtr create_target(int width, int height, GLenum internal_format) {
    return std::make_shared<TextureData>(TextureSpecification::render_target(TextureType::TEX_2D, width, height, internal_format));
}

}    // namespace

bool OITRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

bool OITRenderer::resize(int width, int height) {
    if (width == width_ && height == height_) {
        return true;
    }
    width_  = width;
    height_ = height;

    // Both passes share the depth, so that opaque parts hide transparent ones.
    const auto depth = create_target(width, height, GL_DEPTH_COMPONENT32F);

    opaque_          = std::make_unique<FBOData>();
    opaque_->attach(COLOR, create_target(width, height, GL_RGBA16F));
    opaque_->attach(GL_DEPTH_ATTACHMENT, depth);

    transparent_ = std::make_unique<FBOData>();
    transparent_->attach(ACCUMULATION, create_target(width, height, GL_RGBA16F));
    transparent_->attach(REVEALAGE, create_target(width, height, GL_R16F));
    transparent_->attach(GL_DEPTH_ATTACHMENT, depth);

    if (!opaque_->is_complete() || !transparent_->is_complete()) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to create the render targets");
        return false;
    }
    return true;
}

void OITRenderer::begin_opaque(const Vec3f& background) {
    GLState::set_depth_write(true);    // clearing respects the depth mask
    restart_colors(background);
    opaque_->clear_depth();
}

void OITRenderer::restart_colors(const Vec3f& background) {
    opaque_->clear_color(0, background[0], background[1], background[2], 1.0f);
    GLState::set_viewport(width_, height_);
}

void OITRenderer::begin_transparent() {
    transparent_->clear_color(0, 0.0f, 0.0f, 0.0f, 0.0f);
    transparent_->clear_color(1, 1.0f, 1.0f, 1.0f, 1.0f);    // everything behind is visible
    GLState::set_viewport(width_, height_);
}

void OITRenderer::composite(int target_width, int target_height) {
    GLState::set_viewport(target_width, target_height);
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);

    shader_.start();
    shader_.load_images(*opaque_->attachment(COLOR), *transparent_->attachment(ACCUMULATION), *transparent_->attachment(REVEALAGE));
    fullscreen_vao_.draw_fullscreen_triangle();
    shader_.stop();
}
