#include "color_component.h"

#include <utility>

void ColorComponent::set_constant(const Vec3f& color) {
    color_ = color;
    texture_.reset();
}

void ColorComponent::set_texture(ResourceHandle<TextureResource> texture) {
    texture_ = std::move(texture);
}
