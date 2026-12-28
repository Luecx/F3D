#pragma once

#include "../resources/resource_handle.h"
#include "../resources/texture_resource.h"
#include "material_type.h"

#include <cstdint>
#include <vector>

/**
 * @brief Abstract base class of all materials.
 *
 * A material describes a surface. It knows no shader, the renderers choose one by its type.
 * Changes are noticed automatically and reach the GPU before the next frame.
 */
class Material {
    public:
    virtual ~Material()                             = default;

    Material(const Material&)                       = delete;
    Material&            operator=(const Material&) = delete;

    virtual MaterialType type() const               = 0;

    /// Transparent parts of a model are drawn in their own pass.
    virtual bool is_transparent() const = 0;

    /// All textures that must be on the GPU before the material can be used.
    virtual std::vector<ResourceHandle<TextureResource>> textures() const = 0;

    /// Increases with every change.
    std::uint64_t revision() const {
        return revision_;
    }

    protected:
    Material() = default;

    void mark_changed() {
        ++revision_;
    }

    private:
    std::uint64_t revision_ {0};
};
