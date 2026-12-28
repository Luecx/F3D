#include "water_renderer.h"

#include "../gldata/gl_state.h"
#include "../logging/logging.h"

#include <algorithm>

bool WaterRenderer::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void WaterRenderer::render(const RenderScene& scene, const Frustum& frustum, const FBOData& target) {
    if (!has_visible_water(scene, frustum)) {
        return;
    }
    const auto& size = target.attachment(GL_COLOR_ATTACHMENT0)->specification();
    if (!resize(size.width, size.height)) {
        return;
    }
    {
        const ProfilerScope scope(profiler(), "Copy");
        target.copy_to(*copy_, width_, height_);
    }
    const ProfilerScope scope(profiler(), "Surface");
    target.bind();

    GLState::set_depth_test(true);
    GLState::set_depth_write(true);
    GLState::disable_blending();
    shader_.start();
    shader_.load_scene(*copy_->attachment(GL_COLOR_ATTACHMENT0), *copy_->attachment(GL_DEPTH_ATTACHMENT));
    draw_group(scene, frustum, ShaderGroup::Water);
    shader_.stop();
}

bool WaterRenderer::has_visible_water(const RenderScene& scene, const Frustum& frustum) {
    return std::any_of(scene.items.begin(), scene.items.end(), [&frustum](const RenderItem& item) {
        return item.in_range && item.model->has_group(ShaderGroup::Water) && frustum.intersects(item.bounds);
    });
}

bool WaterRenderer::resize(int width, int height) {
    if (copy_ && width == width_ && height == height_) {
        return true;
    }
    width_            = width;
    height_           = height;
    const auto create = [width, height](GLenum format) {
        return std::make_shared<TextureData>(TextureSpecification::render_target(TextureType::TEX_2D, width, height, format));
    };
    copy_ = std::make_unique<FBOData>();
    copy_->attach(GL_COLOR_ATTACHMENT0, create(GL_RGBA16F));
    copy_->attach(GL_DEPTH_ATTACHMENT, create(GL_DEPTH_COMPONENT32F));
    if (!copy_->is_complete()) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to create the images for the water");
        copy_.reset();
        return false;
    }
    return true;
}
