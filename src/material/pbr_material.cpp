#include "pbr_material.h"

#include <utility>

namespace {

constexpr float MIN_VISIBLE_TRANSMISSION = 0.001f;

}    // namespace

bool PbrMaterial::is_transparent() const {
    return transmission_.texture() || transmission_.value() > MIN_VISIBLE_TRANSMISSION;
}

std::vector<ResourceHandle<TextureResource>> PbrMaterial::textures() const {
    std::vector<ResourceHandle<TextureResource>> result;
    for (const auto* texture : {&base_color_.texture(), &emission_.texture(), &metallic_.texture(), &roughness_.texture(), &transmission_.texture(), &normal_map_}) {
        if (*texture) {
            result.push_back(*texture);
        }
    }
    return result;
}

void PbrMaterial::set_base_color(const ColorComponent& base_color) {
    base_color_ = base_color;
    mark_changed();
}

void PbrMaterial::set_emission(const ColorComponent& emission) {
    emission_ = emission;
    mark_changed();
}

void PbrMaterial::set_metallic(const FloatComponent& metallic) {
    metallic_ = metallic;
    mark_changed();
}

void PbrMaterial::set_roughness(const FloatComponent& roughness) {
    roughness_ = roughness;
    mark_changed();
}

void PbrMaterial::set_transmission(const FloatComponent& transmission) {
    transmission_ = transmission;
    mark_changed();
}

void PbrMaterial::set_normal_map(ResourceHandle<TextureResource> normal_map) {
    normal_map_ = std::move(normal_map);
    mark_changed();
}
