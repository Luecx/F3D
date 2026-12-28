#pragma once

#include "gpu_pbr_material.h"
#include "gpu_unlit_material.h"
#include "material.h"
#include "material_buffer.h"

#include <cstdint>

/** @brief Owns the GPU copy of all materials, one buffer per material type. */
class MaterialManager {
    public:
    static constexpr GLuint UNLIT_BINDING = 2;
    static constexpr GLuint PBR_BINDING   = 3;

    /// Index of the default material that every type has.
    static constexpr std::uint32_t DEFAULT_INDEX = 0;

    MaterialManager();

    /// Adds a material whose textures are on the GPU. Returns its index in the buffer of its type.
    std::uint32_t add(const Material& material);
    void          update(std::uint32_t index, const Material& material);
    void          remove(std::uint32_t index, MaterialType type);

    /// Uploads pending changes and binds all buffers.
    void bind();

    private:
    MaterialBuffer<GpuPbrMaterial>   pbr_materials_;
    MaterialBuffer<GpuUnlitMaterial> unlit_materials_;
};
