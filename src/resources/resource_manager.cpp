#include "resource_manager.h"

#include "../logging/logging.h"

#include <sstream>
#include <thread>
#include <utility>

ResourceManager::ResourceManager(MaterialManager& materials, std::filesystem::path asset_directory)
    : materials_(materials)
    , asset_directory_(std::move(asset_directory)) {}

ResourceManager::~ResourceManager() {
    loading_thread_.stop();
    // Handles that outlive the manager must not free GL objects after the context is gone.
    for (const auto& [key, resource] : resources_) {
        if (resource->state_ == ResourceState::Gpu) {
            unload_from_gpu(*resource);
            resource->state_ = ResourceState::Drive;
        }
    }
}

template<typename T, typename... Args>
std::shared_ptr<T> ResourceManager::find_or_create(const std::string& key, Args&&... args) {
    const std::lock_guard<std::mutex> lock(mutex_);
    auto&                             entry = resources_[key];
    if (!entry) {
        entry = std::make_shared<T>(std::forward<Args>(args)...);
    }
    return std::static_pointer_cast<T>(entry);    // the key starts with the type
}

ResourceHandle<ModelData> ResourceManager::get_model(const std::string& file, const ModelData::Overrides& overrides) {
    return get_model(get_mesh(file, ResourceState::Drive), overrides);
}

ResourceHandle<ModelData> ResourceManager::get_model(const ResourceHandle<MeshData>& mesh, const ModelData::Overrides& overrides) {
    std::ostringstream key;
    key << "model:" << mesh.get();
    for (const auto& [slot, material] : overrides) {
        key << '|' << slot << '=' << material.get();
    }
    return ResourceHandle<ModelData>(find_or_create<ModelData>(key.str(), mesh->name(), mesh, overrides));
}

ResourceHandle<MeshData> ResourceManager::get_mesh(const std::string& file, ResourceState required) {
    const std::string path = find_file(file, "meshes");
    return ResourceHandle<MeshData>(find_or_create<MeshData>("mesh:" + path, *this, path), required);
}

ResourceHandle<MaterialData> ResourceManager::get_material(const std::string& file, const std::string& name, ResourceState required) {
    const std::string path = find_file(file, "meshes");
    return ResourceHandle<MaterialData>(find_or_create<MaterialData>("material:" + path + "|" + name, *this, materials_, path, name), required);
}

ResourceHandle<TextureResource> ResourceManager::get_texture(const std::string& file, ColorSpace color_space, ResourceState required) {
    const std::string path = find_file(file, "textures");
    const std::string key  = (color_space == ColorSpace::Srgb ? "texture-srgb:" : "texture-linear:") + path;
    return ResourceHandle<TextureResource>(find_or_create<TextureResource>(key, *this, path, color_space), required);
}

ResourceHandle<ImageData> ResourceManager::get_image(const std::string& file) {
    const std::string path = find_file(file, "textures");
    return ResourceHandle<ImageData>(find_or_create<ImageData>("image:" + path, path), ResourceState::Ram);
}

ResourceHandle<MaterialData> ResourceManager::add_material(const std::string& name, std::unique_ptr<Material> material) {
    // Two materials with the same name are different materials, so the key gets a number.
    const std::string key = "added-material:" + std::to_string(added_materials_++);
    return ResourceHandle<MaterialData>(find_or_create<MaterialData>(key, *this, materials_, name, std::move(material)));
}

ResourceHandle<MeshData> ResourceManager::add_mesh(const std::string& name, MeshGeometry geometry) {
    const std::string key = "added-mesh:" + std::to_string(added_meshes_++);
    return ResourceHandle<MeshData>(find_or_create<MeshData>(key, *this, name, std::move(geometry)));
}

void ResourceManager::update(std::chrono::microseconds upload_budget) {
    // Only this thread removes entries, so the pointers stay valid without the lock.
    std::vector<std::pair<std::string, ResourceData*>> resources;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        resources.reserve(resources_.size());
        for (const auto& [key, resource] : resources_) {
            resources.emplace_back(key, resource.get());
        }
    }

    const auto deadline = std::chrono::steady_clock::now() + upload_budget;
    bool       uploaded = false;    // at least one upload per frame, otherwise a small budget would never finish
    for (const auto& [key, resource] : resources) {
        if (resource->is_loading()) {
            continue;
        }
        finish_ram_load(*resource);
        if (resource->state_ == ResourceState::Failed) {
            continue;
        }

        if (needs_ram(*resource)) {
            request_ram_load(key, *resource);
            continue;
        }
        if (needs_gpu(*resource)) {
            if (!uploaded || std::chrono::steady_clock::now() < deadline) {
                uploaded |= upload(*resource);
            }
        } else if (resource->state_ == ResourceState::Gpu) {
            resource->refresh_gpu();
        }
        unload_unused(*resource);
    }
    remove_unreferenced();
}

void ResourceManager::finish_loading() {
    do {
        update(std::chrono::hours(1));
        std::this_thread::sleep_for(std::chrono::microseconds(200));
    } while (is_loading());
}

bool ResourceManager::is_loading() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& [key, resource] : resources_) {
        if (resource->is_loading() || !resource->load_error_.empty()) {
            return true;
        }
        const bool waits_for_update = resource->state_ == ResourceState::Drive && resource->is_required(ResourceState::Ram);
        if (resource->state_ != ResourceState::Failed && (waits_for_update || needs_ram(*resource) || needs_gpu(*resource))) {
            return true;
        }
    }
    return false;
}

std::size_t ResourceManager::resource_count() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return resources_.size();
}

std::string ResourceManager::find_file(const std::string& file, const char* subfolder) const {
    namespace fs = std::filesystem;
    for (const fs::path& candidate : {fs::path(file), asset_directory_ / file, asset_directory_ / subfolder / file}) {
        std::error_code error;
        if (fs::is_regular_file(candidate, error)) {
            return fs::weakly_canonical(candidate).string();
        }
    }
    return file;    // loading reports the missing file
}

bool ResourceManager::needs_ram(const ResourceData& resource) {
    const bool wanted = resource.is_required(ResourceState::Ram) && !resource.ram_reload_failed_;
    return !resource.has_ram_data() && (wanted || needs_gpu(resource));
}

bool ResourceManager::needs_gpu(const ResourceData& resource) {
    return resource.state_ != ResourceState::Gpu && resource.is_required(ResourceState::Gpu);
}

void ResourceManager::fail(ResourceData& resource, const std::string& reason) {
    if (resource.state_ == ResourceState::Gpu) {
        // Only the RAM copy could not be read again. The GPU data is still good.
        resource.ram_reload_failed_ = true;
        logging::log(logging::RESOURCES, logging::ERROR, "Failed to reload " + resource.name() + ": " + reason);
        return;
    }
    resource.state_ = ResourceState::Failed;
    logging::log(logging::RESOURCES, logging::ERROR, "Failed to load " + resource.name() + ": " + reason);
}

void ResourceManager::finish_ram_load(ResourceData& resource) {
    if (!resource.load_error_.empty()) {
        fail(resource, std::exchange(resource.load_error_, {}));
    } else if (resource.state_ == ResourceState::Drive && resource.has_ram_data()) {
        resource.state_ = ResourceState::Ram;
    }
}

void ResourceManager::request_ram_load(const std::string& key, ResourceData& resource) {
    std::shared_ptr<ResourceData> shared;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        shared = resources_.at(key);
    }
    logging::log(logging::RESOURCES, logging::DEBUG, "Loading " + resource.name());
    loading_thread_.enqueue(std::move(shared));
}

bool ResourceManager::upload(ResourceData& resource) {
    try {
        resource.gpu_prepared_ = true;
        if (!resource.prepare_gpu()) {
            return false;
        }
        resource.load_to_gpu();
        resource.state_ = ResourceState::Gpu;
        logging::log(logging::RESOURCES, logging::INFO, "Loaded " + resource.name());
        return true;
    } catch (const std::exception& error) {
        unload_from_gpu(resource);
        fail(resource, error.what());
        return false;
    }
}

void ResourceManager::unload_from_gpu(ResourceData& resource) {
    resource.unload_from_gpu();
    resource.gpu_prepared_      = false;
    resource.ram_reload_failed_ = false;
}

void ResourceManager::unload_unused(ResourceData& resource) {
    // An upload that was given up while it waited for other resources has requested them already.
    if (resource.gpu_prepared_ && !resource.is_required(ResourceState::Gpu)) {
        unload_from_gpu(resource);
        resource.state_ = ResourceState::Ram;
    }
    const bool waits_for_upload = needs_gpu(resource);
    if (!resource.is_required(ResourceState::Ram) && !waits_for_upload) {
        resource.unload_from_ram();
        resource.ram_reload_failed_ = false;
    }
    if (resource.state_ == ResourceState::Ram && !resource.has_ram_data()) {
        resource.state_ = ResourceState::Drive;
    }
}

void ResourceManager::remove_unreferenced() {
    std::vector<std::shared_ptr<ResourceData>> removed;    // destroyed after the lock is released
    const std::lock_guard<std::mutex>          lock(mutex_);
    for (auto it = resources_.begin(); it != resources_.end();) {
        // New references are only created from existing handles or by the get functions, which need the lock.
        if (it->second.use_count() == 1) {
            if (it->second->state_ == ResourceState::Gpu) {
                unload_from_gpu(*it->second);
            }
            removed.push_back(std::move(it->second));
            it = resources_.erase(it);
        } else {
            ++it;
        }
    }
}
