#pragma once

#include "../resources/resource_handle.h"
#include "../resources/texture_resource.h"

/** @brief Scalar value of a material: either a constant or the red channel of a texture. */
class FloatComponent {
    public:
    FloatComponent() = default;
    explicit FloatComponent(float value)
        : value_(value) {}

    void set_constant(float value);

    /// Uses a texture. With @p inverted the material reads 1 - texture, e.g. opacity as transmission.
    void  set_texture(ResourceHandle<TextureResource> texture, bool inverted = false);

    float value() const {
        return value_;
    }
    bool inverted() const {
        return inverted_;
    }
    const ResourceHandle<TextureResource>& texture() const {
        return texture_;
    }

    private:
    float                           value_ {0.0f};
    bool                            inverted_ {false};
    ResourceHandle<TextureResource> texture_;
};
