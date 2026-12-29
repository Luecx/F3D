#include "view_images.h"

#include <memory>

ViewImages::ViewImages(int width, int height) {
    // Often seen small or from the side, so they need the same filters as the textures of materials.
    auto color             = TextureSpecification::render_target(TextureType::TEX_2D, width, height, GL_RGBA16F);
    color.generate_mipmaps = true;
    color.min_filter       = GL_LINEAR_MIPMAP_LINEAR;
    color.max_anisotropy   = 8.0f;
    for (FBOData& framebuffer : framebuffers_) {
        framebuffer.attach(GL_COLOR_ATTACHMENT0, std::make_shared<TextureData>(color));
        framebuffer.clear_color(0, 0.0f, 0.0f, 0.0f, 1.0f);
        framebuffer.attachment(GL_COLOR_ATTACHMENT0)->update_mipmaps();
    }
}

void ViewImages::swap() {
    framebuffers_[next_].attachment(GL_COLOR_ATTACHMENT0)->update_mipmaps();
    next_ = 1 - next_;
}
