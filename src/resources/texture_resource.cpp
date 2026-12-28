#include "texture_resource.h"

#include "resource_manager.h"

#include <stdexcept>

namespace {

TextureSpecification specification_for(const ImageBuffer& image, ColorSpace color_space) {
    const bool           srgb = color_space == ColorSpace::Srgb;
    TextureSpecification specification;
    specification.width  = image.width();
    specification.height = image.height();
    switch (image.channels()) {
        // There is no sRGB format with one or two channels in OpenGL.
        case 1:
            specification.internal_format = GL_R8;
            specification.data_format     = GL_RED;
            break;
        case 2:
            specification.internal_format = GL_RG8;
            specification.data_format     = GL_RG;
            break;
        case 3:
            specification.internal_format = srgb ? GL_SRGB8 : GL_RGB8;
            specification.data_format     = GL_RGB;
            break;
        default:
            specification.internal_format = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
            specification.data_format     = GL_RGBA;
            break;
    }
    return specification;
}

}    // namespace

TextureResource::TextureResource(ResourceManager& manager, const std::string& file, ColorSpace color_space)
    : ResourceData(file)
    , manager_(manager)
    , color_space_(color_space) {}

void TextureResource::load_to_ram() {
    image_ = manager_.get_image(name());
}

bool TextureResource::prepare_gpu() {
    if (image_->state() == ResourceState::Failed) {
        throw std::runtime_error("image failed to load");
    }
    return image_->image() != nullptr;
}

void TextureResource::load_to_gpu() {
    const ImageBuffer& image = *image_->image();
    texture_                 = std::make_unique<TextureData>(specification_for(image, color_space_), image.pixels());
}
