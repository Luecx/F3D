#include "mtl_loader.h"

#include "../material/pbr_material.h"
#include "../material/unlit_material.h"
#include "resource_manager.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <stdexcept>

namespace {

constexpr float MAX_SHININESS = 1000.0f;    // upper end of Ns

/// Ns describes the same thing as roughness, only the other way round.
float roughness_from_shininess(float shininess) {
    return std::sqrt(1.0f - std::clamp(shininess / MAX_SHININESS, 0.0f, 1.0f));
}

std::optional<std::string> first_texture(const MtlSection& section, std::initializer_list<const char*> keywords) {
    for (const char* keyword : keywords) {
        if (auto file = section.texture(keyword)) {
            return file;
        }
    }
    return std::nullopt;
}

}    // namespace

std::unique_ptr<Material> MtlLoader::load(const std::string& file, const std::string& name) const {
    const auto section = MtlSection::read(file, name);
    if (!section) {
        throw std::runtime_error("material not found");
    }
    const auto  directory    = std::filesystem::path(file).parent_path();
    const float illumination = section->number("illum").value_or(2.0f);
    return illumination == 0.0f ? create_unlit(*section, directory) : create_pbr(*section, directory);
}

bool MtlLoader::contains(const std::string& file, const std::string& name) {
    return MtlSection::read(file, name).has_value();
}

std::unique_ptr<Material> MtlLoader::create_pbr(const MtlSection& section, const std::filesystem::path& directory) const {
    auto           material = std::make_unique<PbrMaterial>();

    ColorComponent base_color(section.color("Kd").value_or(material->base_color().color()));
    if (const auto file = section.texture("map_Kd")) {
        base_color.set_texture(texture(directory, *file, ColorSpace::Srgb));
    }
    material->set_base_color(base_color);

    ColorComponent emission(section.color("Ke").value_or(Vec3f {0.0f, 0.0f, 0.0f}));
    if (const auto file = section.texture("map_Ke")) {
        emission.set_texture(texture(directory, *file, ColorSpace::Srgb));
    }
    material->set_emission(emission);

    FloatComponent metallic(section.number("Pm").value_or(0.0f));
    if (const auto file = section.texture("map_Pm")) {
        metallic.set_texture(texture(directory, *file, ColorSpace::Linear));
    }
    material->set_metallic(metallic);

    FloatComponent roughness = material->roughness();
    if (const auto value = section.number("Pr")) {
        roughness.set_constant(*value);
    } else if (const auto shininess = section.number("Ns")) {
        roughness.set_constant(roughness_from_shininess(*shininess));
    }
    if (const auto file = section.texture("map_Pr")) {
        roughness.set_texture(texture(directory, *file, ColorSpace::Linear));
    }
    material->set_roughness(roughness);

    FloatComponent transmission(0.0f);
    if (const auto opacity = section.number("d")) {
        transmission.set_constant(1.0f - *opacity);
    } else if (const auto transparency = section.number("Tr")) {
        transmission.set_constant(*transparency);
    }
    if (const auto file = section.texture("map_d")) {
        transmission.set_texture(texture(directory, *file, ColorSpace::Linear), true);    // the file stores the opacity
    }
    material->set_transmission(transmission);

    if (const auto file = first_texture(section, {"norm", "map_Bump", "map_bump", "bump"})) {
        material->set_normal_map(texture(directory, *file, ColorSpace::Linear));
    }
    return material;
}

std::unique_ptr<Material> MtlLoader::create_unlit(const MtlSection& section, const std::filesystem::path& directory) const {
    auto           material = std::make_unique<UnlitMaterial>();
    ColorComponent color(section.color("Kd").value_or(Vec3f {1.0f, 1.0f, 1.0f}));
    if (const auto file = section.texture("map_Kd")) {
        color.set_texture(texture(directory, *file, ColorSpace::Srgb));
    }
    material->set_color(color);
    return material;
}

ResourceHandle<TextureResource> MtlLoader::texture(const std::filesystem::path& directory, const std::string& file, ColorSpace color_space) const {
    // Only a reference. The texture is loaded once the material is needed on the GPU.
    return resources_.get_texture((directory / file).string(), color_space, ResourceState::Drive);
}
