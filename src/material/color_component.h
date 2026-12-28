#pragma once

#include "../math/mat.h"
#include "../resources/resource_handle.h"
#include "../resources/texture_resource.h"

/** @brief Color of a material: either a constant or a texture. */
class ColorComponent {
    public:
    ColorComponent() = default;
    explicit ColorComponent(const Vec3f& color)
        : color_(color) {}

    void         set_constant(const Vec3f& color);
    void         set_texture(ResourceHandle<TextureResource> texture);

    const Vec3f& color() const {
        return color_;
    }
    const ResourceHandle<TextureResource>& texture() const {
        return texture_;
    }

    private:
    Vec3f                           color_ {1.0f, 1.0f, 1.0f};
    ResourceHandle<TextureResource> texture_;
};
