#include "material_manager.h"

#include "foliage_material.h"
#include "hologram_material.h"
#include "ocean_material.h"
#include "pbr_material.h"
#include "shield_material.h"
#include "terrain_material.h"
#include "unlit_material.h"
#include "water_material.h"

MaterialManager::MaterialManager() {
    // They take DEFAULT_INDEX because the buffers are still empty.
    pbr_materials_.add(GpuPbrMaterial(PbrMaterial()));
    unlit_materials_.add(GpuUnlitMaterial(UnlitMaterial()));
    terrain_materials_.add(GpuTerrainMaterial(TerrainMaterial()));
    foliage_materials_.add(GpuFoliageMaterial(FoliageMaterial()));
    water_materials_.add(GpuWaterMaterial(WaterMaterial()));
    ocean_materials_.add(GpuOceanMaterial(OceanMaterial()));
    shield_materials_.add(GpuShieldMaterial(ShieldMaterial()));
    hologram_materials_.add(GpuHologramMaterial(HologramMaterial()));
}

std::uint32_t MaterialManager::add(const Material& material) {
    switch (material.type()) {
        case MaterialType::Pbr: return pbr_materials_.add(GpuPbrMaterial(static_cast<const PbrMaterial&>(material)));
        case MaterialType::Unlit: return unlit_materials_.add(GpuUnlitMaterial(static_cast<const UnlitMaterial&>(material)));
        case MaterialType::Terrain: return terrain_materials_.add(GpuTerrainMaterial(static_cast<const TerrainMaterial&>(material)));
        case MaterialType::Foliage: return foliage_materials_.add(GpuFoliageMaterial(static_cast<const FoliageMaterial&>(material)));
        case MaterialType::Water: return water_materials_.add(GpuWaterMaterial(static_cast<const WaterMaterial&>(material)));
        case MaterialType::Ocean: return ocean_materials_.add(GpuOceanMaterial(static_cast<const OceanMaterial&>(material)));
        case MaterialType::Shield: return shield_materials_.add(GpuShieldMaterial(static_cast<const ShieldMaterial&>(material)));
        case MaterialType::Hologram: return hologram_materials_.add(GpuHologramMaterial(static_cast<const HologramMaterial&>(material)));
    }
    return DEFAULT_INDEX;
}

void MaterialManager::update(std::uint32_t index, const Material& material) {
    switch (material.type()) {
        case MaterialType::Pbr: pbr_materials_.set(index, GpuPbrMaterial(static_cast<const PbrMaterial&>(material))); break;
        case MaterialType::Unlit: unlit_materials_.set(index, GpuUnlitMaterial(static_cast<const UnlitMaterial&>(material))); break;
        case MaterialType::Terrain: terrain_materials_.set(index, GpuTerrainMaterial(static_cast<const TerrainMaterial&>(material))); break;
        case MaterialType::Foliage: foliage_materials_.set(index, GpuFoliageMaterial(static_cast<const FoliageMaterial&>(material))); break;
        case MaterialType::Water: water_materials_.set(index, GpuWaterMaterial(static_cast<const WaterMaterial&>(material))); break;
        case MaterialType::Ocean: ocean_materials_.set(index, GpuOceanMaterial(static_cast<const OceanMaterial&>(material))); break;
        case MaterialType::Shield: shield_materials_.set(index, GpuShieldMaterial(static_cast<const ShieldMaterial&>(material))); break;
        case MaterialType::Hologram: hologram_materials_.set(index, GpuHologramMaterial(static_cast<const HologramMaterial&>(material))); break;
    }
}

void MaterialManager::remove(std::uint32_t index, MaterialType type) {
    switch (type) {
        case MaterialType::Pbr: pbr_materials_.remove(index); break;
        case MaterialType::Unlit: unlit_materials_.remove(index); break;
        case MaterialType::Terrain: terrain_materials_.remove(index); break;
        case MaterialType::Foliage: foliage_materials_.remove(index); break;
        case MaterialType::Water: water_materials_.remove(index); break;
        case MaterialType::Ocean: ocean_materials_.remove(index); break;
        case MaterialType::Shield: shield_materials_.remove(index); break;
        case MaterialType::Hologram: hologram_materials_.remove(index); break;
    }
}

void MaterialManager::bind() {
    bool changed = false;
    changed |= pbr_materials_.upload();
    changed |= unlit_materials_.upload();
    changed |= terrain_materials_.upload();
    changed |= foliage_materials_.upload();
    changed |= water_materials_.upload();
    changed |= ocean_materials_.upload();
    changed |= shield_materials_.upload();
    changed |= hologram_materials_.upload();
    revision_ += changed ? 1 : 0;

    pbr_materials_.bind(PBR_BINDING);
    unlit_materials_.bind(UNLIT_BINDING);
    terrain_materials_.bind(TERRAIN_BINDING);
    foliage_materials_.bind(FOLIAGE_BINDING);
    water_materials_.bind(WATER_BINDING);
    ocean_materials_.bind(OCEAN_BINDING);
    shield_materials_.bind(SHIELD_BINDING);
    hologram_materials_.bind(HOLOGRAM_BINDING);
}
