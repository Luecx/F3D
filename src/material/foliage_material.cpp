#include "foliage_material.h"

std::vector<ResourceHandle<TextureResource>> FoliageMaterial::textures() const {
    if (color_.texture()) {
        return {color_.texture()};
    }
    return {};
}

void FoliageMaterial::set_color(const ColorComponent& color) {
    color_ = color;
    mark_changed();
}

void FoliageMaterial::set_translucency(const Vec3f& translucency) {
    translucency_ = translucency;
    mark_changed();
}

void FoliageMaterial::set_roughness(float roughness) {
    roughness_ = roughness;
    mark_changed();
}
