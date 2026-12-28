#include "material_manager.h"

#include "pbr_material.h"
#include "unlit_material.h"

MaterialManager::MaterialManager() {
    // They take DEFAULT_INDEX because the buffers are still empty.
    pbr_materials_.add(GpuPbrMaterial(PbrMaterial()));
    unlit_materials_.add(GpuUnlitMaterial(UnlitMaterial()));
}

std::uint32_t MaterialManager::add(const Material& material) {
    switch (material.type()) {
        case MaterialType::Pbr: return pbr_materials_.add(GpuPbrMaterial(static_cast<const PbrMaterial&>(material)));
        case MaterialType::Unlit: return unlit_materials_.add(GpuUnlitMaterial(static_cast<const UnlitMaterial&>(material)));
    }
    return DEFAULT_INDEX;
}

void MaterialManager::update(std::uint32_t index, const Material& material) {
    switch (material.type()) {
        case MaterialType::Pbr: pbr_materials_.set(index, GpuPbrMaterial(static_cast<const PbrMaterial&>(material))); break;
        case MaterialType::Unlit: unlit_materials_.set(index, GpuUnlitMaterial(static_cast<const UnlitMaterial&>(material))); break;
    }
}

void MaterialManager::remove(std::uint32_t index, MaterialType type) {
    switch (type) {
        case MaterialType::Pbr: pbr_materials_.remove(index); break;
        case MaterialType::Unlit: unlit_materials_.remove(index); break;
    }
}

void MaterialManager::bind() {
    pbr_materials_.upload();
    unlit_materials_.upload();
    pbr_materials_.bind(PBR_BINDING);
    unlit_materials_.bind(UNLIT_BINDING);
}
