#pragma once

#include "../material/material.h"
#include "color_space.h"
#include "mtl_section.h"
#include "resource_handle.h"
#include "texture_resource.h"

#include <filesystem>
#include <memory>
#include <string>

class ResourceManager;

/**
 * @brief Creates materials from MTL files.
 *
 * `illum 0` gives an UnlitMaterial, everything else a PbrMaterial. The PBR extension (Pr, Pm, norm, map_Pr,
 * map_Pm) is supported. Without Pr the roughness is derived from the shininess Ns.
 */
class MtlLoader {
    public:
    explicit MtlLoader(ResourceManager& resources)
        : resources_(resources) {}

    /// Throws if the file or the material does not exist.
    std::unique_ptr<Material> load(const std::string& file, const std::string& name) const;

    /// Whether a file defines a material. False if the file does not exist.
    static bool contains(const std::string& file, const std::string& name);

    private:
    std::unique_ptr<Material>       create_pbr(const MtlSection& section, const std::filesystem::path& directory) const;
    std::unique_ptr<Material>       create_unlit(const MtlSection& section, const std::filesystem::path& directory) const;

    ResourceHandle<TextureResource> texture(const std::filesystem::path& directory, const std::string& file, ColorSpace color_space) const;

    ResourceManager&                resources_;
};
