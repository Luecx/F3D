#pragma once

#include "../gpu/gpu_foliage_material.h"
#include "../gpu/gpu_hologram_material.h"
#include "../gpu/gpu_ocean_material.h"
#include "../gpu/gpu_pbr_material.h"
#include "../gpu/gpu_shield_material.h"
#include "../gpu/gpu_terrain_material.h"
#include "../gpu/gpu_unlit_material.h"
#include "../gpu/gpu_water_material.h"
#include "material.h"
#include "material_buffer.h"

#include <cstdint>

/** @brief Owns the GPU copy of all materials, one buffer per material type. */
class MaterialManager {
    public:
    // 4 is taken by ModelData::MATERIAL_TABLE_BINDING
    static constexpr GLuint UNLIT_BINDING    = 2;
    static constexpr GLuint PBR_BINDING      = 3;
    static constexpr GLuint TERRAIN_BINDING  = 5;
    static constexpr GLuint FOLIAGE_BINDING  = 6;
    static constexpr GLuint WATER_BINDING    = 7;
    static constexpr GLuint OCEAN_BINDING    = 9;     // 8 is taken by TextShader::GLYPH_BINDING
    static constexpr GLuint SHIELD_BINDING   = 14;    // 10 to 13 are taken by particles and flames
    static constexpr GLuint HOLOGRAM_BINDING = 15;

    /// Index of the default material that every type has.
    static constexpr std::uint32_t DEFAULT_INDEX = 0;

    MaterialManager();

    /// Adds a material whose textures are on the GPU. Returns its index in the buffer of its type.
    std::uint32_t add(const Material& material);
    void          update(std::uint32_t index, const Material& material);
    void          remove(std::uint32_t index, MaterialType type);

    /// Uploads pending changes and binds all buffers.
    void bind();

    /// Increases whenever bind() has uploaded changes.
    std::uint64_t revision() const {
        return revision_;
    }

    private:
    MaterialBuffer<GpuPbrMaterial>      pbr_materials_;
    MaterialBuffer<GpuUnlitMaterial>    unlit_materials_;
    MaterialBuffer<GpuTerrainMaterial>  terrain_materials_;
    MaterialBuffer<GpuFoliageMaterial>  foliage_materials_;
    MaterialBuffer<GpuWaterMaterial>    water_materials_;
    MaterialBuffer<GpuOceanMaterial>    ocean_materials_;
    MaterialBuffer<GpuShieldMaterial>   shield_materials_;
    MaterialBuffer<GpuHologramMaterial> hologram_materials_;
    std::uint64_t                       revision_ {0};
};
