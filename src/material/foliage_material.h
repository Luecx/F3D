#pragma once

#include "color_component.h"
#include "material.h"

/**
 * @brief Leaves, needles and grass: thin, cut out by a texture and lit from behind, too.
 *
 * The alpha channel of the color texture is the shape. The normals of the mesh are used as they are, even on back
 * faces, so that the many small faces of a tree can be shaded like one round crown. Every instance can change the
 * brightness of the three color channels with its custom data, 0 changes nothing. Draw it double-sided.
 */
class FoliageMaterial : public Material {
    public:
    FoliageMaterial() = default;

    MaterialType type() const override {
        return MaterialType::Foliage;
    }
    bool is_transparent() const override {
        return false;    // every pixel is either there or not
    }
    std::vector<ResourceHandle<TextureResource>> textures() const override;

    void                                         set_color(const ColorComponent& color);

    /// Color of the light that shines through, relative to the color of the leaf.
    void                  set_translucency(const Vec3f& translucency);
    void                  set_roughness(float roughness);

    const ColorComponent& color() const {
        return color_;
    }
    const Vec3f& translucency() const {
        return translucency_;
    }
    float roughness() const {
        return roughness_;
    }

    private:
    ColorComponent color_ {Vec3f {0.2f, 0.4f, 0.1f}};
    Vec3f          translucency_ {1.0f, 1.0f, 0.5f};
    float          roughness_ {0.6f};
};
