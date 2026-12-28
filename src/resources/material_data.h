#pragma once

#include "../material/material.h"
#include "resource_data.h"
#include "resource_handle.h"
#include "texture_resource.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class MaterialManager;
class ResourceManager;

/**
 * @brief A material together with its place in the material buffer.
 *
 * Comes either from an MTL file or from the application. The material itself always stays in RAM, so that
 * the application can change it at any time.
 */
class MaterialData : public ResourceData {
    public:
    /// The material @p material_name from an MTL file.
    MaterialData(ResourceManager& resources, MaterialManager& materials, const std::string& file, const std::string& material_name);

    /// A material that was created by the application.
    MaterialData(ResourceManager& resources, MaterialManager& materials, const std::string& name, std::unique_ptr<Material> material);

    /// The material or nullptr while it is not loaded. Changes become visible in the next frame.
    Material* material() {
        return is_loading() ? nullptr : material_.get();
    }
    const Material* material() const {
        return is_loading() ? nullptr : material_.get();
    }

    /// Index in the material buffer of the material's type. The default material until it is on the GPU.
    std::uint32_t index() const {
        return index_;
    }

    protected:
    void load_to_ram() override;
    void unload_from_ram() override {}
    bool has_ram_data() const override {
        return material_ != nullptr;
    }
    bool prepare_gpu() override;
    void load_to_gpu() override;
    void unload_from_gpu() override;
    void refresh_gpu() override;

    private:
    ResourceManager&                             resources_;
    MaterialManager&                             materials_;
    std::string                                  file_;
    std::string                                  material_name_;
    std::unique_ptr<Material>                    material_;

    std::uint32_t                                index_ {0};
    std::uint64_t                                uploaded_revision_ {0};
    std::vector<ResourceHandle<TextureResource>> textures_;            ///< Keeps the used textures on the GPU.
    std::vector<ResourceHandle<TextureResource>> pending_textures_;    ///< Textures a change is waiting for.
};
