#pragma once

#include "color_component.h"
#include "float_component.h"
#include "material.h"

/** @brief Physically based material that reacts to light and shadow. */
class PbrMaterial : public Material {
    public:
    PbrMaterial() = default;

    MaterialType type() const override {
        return MaterialType::Pbr;
    }
    bool                                         is_transparent() const override;
    std::vector<ResourceHandle<TextureResource>> textures() const override;

    void                                         set_base_color(const ColorComponent& base_color);
    void                                         set_emission(const ColorComponent& emission);
    void                                         set_metallic(const FloatComponent& metallic);
    void                                         set_roughness(const FloatComponent& roughness);

    /// 0 is opaque, 1 lets all light through.
    void set_transmission(const FloatComponent& transmission);

    /// Tangent-space normal map in OpenGL convention (green points up).
    void                  set_normal_map(ResourceHandle<TextureResource> normal_map);

    const ColorComponent& base_color() const {
        return base_color_;
    }
    const ColorComponent& emission() const {
        return emission_;
    }
    const FloatComponent& metallic() const {
        return metallic_;
    }
    const FloatComponent& roughness() const {
        return roughness_;
    }
    const FloatComponent& transmission() const {
        return transmission_;
    }
    const ResourceHandle<TextureResource>& normal_map() const {
        return normal_map_;
    }

    private:
    ColorComponent                  base_color_ {Vec3f {0.82f, 0.78f, 0.74f}};
    ColorComponent                  emission_ {Vec3f {0.0f, 0.0f, 0.0f}};
    FloatComponent                  metallic_ {0.0f};
    FloatComponent                  roughness_ {0.5f};
    FloatComponent                  transmission_ {0.0f};
    ResourceHandle<TextureResource> normal_map_;
};
