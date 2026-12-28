#include "unlit_material.h"

std::vector<ResourceHandle<TextureResource>> UnlitMaterial::textures() const {
    if (color_.texture()) {
        return {color_.texture()};
    }
    return {};
}

void UnlitMaterial::set_color(const ColorComponent& color) {
    color_ = color;
    mark_changed();
}
