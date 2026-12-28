#include "material_data.h"

#include "../material/material_manager.h"
#include "mtl_loader.h"

#include <algorithm>
#include <utility>

MaterialData::MaterialData(ResourceManager& resources, MaterialManager& materials, const std::string& file, const std::string& material_name)
    : ResourceData(file + ":" + material_name)
    , resources_(resources)
    , materials_(materials)
    , file_(file)
    , material_name_(material_name) {}

MaterialData::MaterialData(ResourceManager& resources, MaterialManager& materials, const std::string& name, std::unique_ptr<Material> material)
    : ResourceData(name)
    , resources_(resources)
    , materials_(materials)
    , material_(std::move(material)) {}

void MaterialData::load_to_ram() {
    material_ = MtlLoader(resources_).load(file_, material_name_);
}

bool MaterialData::prepare_gpu() {
    // Build the new list first, so that textures used before and after a change stay loaded.
    std::vector<ResourceHandle<TextureResource>> textures;
    for (const auto& texture : material_->textures()) {
        textures.push_back(texture.with_state(ResourceState::Gpu));
    }
    // While a change waits for its textures, the GPU still reads the old ones.
    const bool ready =
        std::all_of(textures.begin(), textures.end(), [](const auto& texture) { return texture->state() == ResourceState::Gpu || texture->state() == ResourceState::Failed; });
    if (ready || state() != ResourceState::Gpu) {
        textures_ = std::move(textures);
        pending_textures_.clear();
    } else {
        pending_textures_ = std::move(textures);
    }
    return ready;
}

void MaterialData::load_to_gpu() {
    index_             = materials_.add(*material_);
    uploaded_revision_ = material_->revision();
}

void MaterialData::unload_from_gpu() {
    if (index_ != MaterialManager::DEFAULT_INDEX) {
        materials_.remove(index_, material_->type());
        index_ = MaterialManager::DEFAULT_INDEX;
    }
    textures_.clear();
    pending_textures_.clear();
}

void MaterialData::refresh_gpu() {
    if (material_->revision() != uploaded_revision_ && prepare_gpu()) {
        materials_.update(index_, *material_);
        uploaded_revision_ = material_->revision();
    }
}
