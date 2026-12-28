#pragma once

#include "../material/material.h"
#include "color_space.h"
#include "image_data.h"
#include "loading_thread.h"
#include "material_data.h"
#include "mesh_data.h"
#include "model_data.h"
#include "resource_handle.h"
#include "texture_resource.h"

#include <chrono>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class MaterialManager;

/**
 * @brief Loads, shares and frees all resources.
 *
 * Every get function returns immediately. The same file always gives the same resource. The loading thread
 * reads the files, update() moves finished resources to the GPU and frees what nobody uses any more.
 *
 * The get functions may be called from any thread, everything else belongs to the render thread.
 */
class ResourceManager {
    public:
    static constexpr std::chrono::microseconds DEFAULT_UPLOAD_BUDGET {4000};

    /// @param asset_directory Relative paths are searched here, too. Subfolders are `meshes` and `textures`.
    ResourceManager(MaterialManager& materials, std::filesystem::path asset_directory);
    ~ResourceManager();

    ResourceManager(const ResourceManager&)            = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    /// A mesh with the materials from its MTL file. @p overrides replaces the materials of single slots.
    ResourceHandle<ModelData>    get_model(const std::string& file, const ModelData::Overrides& overrides = {});
    ResourceHandle<ModelData>    get_model(const ResourceHandle<MeshData>& mesh, const ModelData::Overrides& overrides = {});
    ResourceHandle<MaterialData> get_material(const std::string& file, const std::string& name, ResourceState required = ResourceState::Gpu);

    /// The geometry of an OBJ file. Use ResourceState::Ram to read the triangles.
    ResourceHandle<MeshData>        get_mesh(const std::string& file, ResourceState required = ResourceState::Gpu);
    ResourceHandle<TextureResource> get_texture(const std::string& file, ColorSpace color_space, ResourceState required = ResourceState::Gpu);
    ResourceHandle<ImageData>       get_image(const std::string& file);

    /// Turns a material created by the application into a resource.
    ResourceHandle<MaterialData> add_material(const std::string& name, std::unique_ptr<Material> material);

    /// Turns geometry created by the application into a resource.
    ResourceHandle<MeshData> add_mesh(const std::string& name, MeshGeometry geometry);

    /// Uploads finished resources until the time is used up. Called once per frame.
    void update(std::chrono::microseconds upload_budget = DEFAULT_UPLOAD_BUDGET);

    /// Waits until all requested resources are loaded or failed.
    void finish_loading();

    /// True while something requested is not loaded yet.
    bool is_loading() const;

    /// Number of resources that are currently known.
    std::size_t resource_count() const;

    private:
    template<typename T, typename... Args>
    std::shared_ptr<T>                                   find_or_create(const std::string& key, Args&&... args);

    std::string                                          find_file(const std::string& file, const char* subfolder) const;

    static bool                                          needs_ram(const ResourceData& resource);
    static bool                                          needs_gpu(const ResourceData& resource);
    static void                                          fail(ResourceData& resource, const std::string& reason);

    void                                                 finish_ram_load(ResourceData& resource);
    void                                                 request_ram_load(const std::string& key, ResourceData& resource);
    bool                                                 upload(ResourceData& resource);
    static void                                          unload_from_gpu(ResourceData& resource);
    void                                                 unload_unused(ResourceData& resource);
    void                                                 remove_unreferenced();

    MaterialManager&                                     materials_;
    std::filesystem::path                                asset_directory_;
    unsigned long                                        added_materials_ {0};
    unsigned long                                        added_meshes_ {0};

    mutable std::mutex                                   mutex_;    ///< Guards resources_, held only for lookups.
    std::map<std::string, std::shared_ptr<ResourceData>> resources_;

    LoadingThread                                        loading_thread_;    ///< Last member: stops before the resources are gone.
};
