#include "float_component.h"

#include <utility>

void FloatComponent::set_constant(float value) {
    value_ = value;
    texture_.reset();
    inverted_ = false;
}

void FloatComponent::set_texture(ResourceHandle<TextureResource> texture, bool inverted) {
    texture_  = std::move(texture);
    inverted_ = inverted;
}
