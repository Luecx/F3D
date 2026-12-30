#pragma once

#include "../math/mat.h"
#include "material.h"

/**
 * @brief Shows any model as a hologram: in one glowing color with moving lines and bright edges. Now and then some stripes slip.
 *
 * The first value of Instance::custom says how much is missing, from 0 to 1. So a model can build up from its lowest to its highest
 * point. Holograms should cast no shadows.
 */
class HologramMaterial : public Material {
    public:
    HologramMaterial() = default;

    MaterialType type() const override {
        return MaterialType::Hologram;
    }
    bool is_transparent() const override {
        return false;    // drawn in its own pass, not by the RendererTransparent
    }
    std::vector<ResourceHandle<TextureResource>> textures() const override {
        return {};
    }

    /// The only color of the hologram.
    void set_color(const Vec3f& color);

    /// Brightness of the color.
    void set_intensity(float intensity);

    /// How much the hologram hides what is behind it, from 0 to 1. In daylight it needs some.
    void set_coverage(float coverage);

    /// Distance between two lines, in meters.
    void set_line_distance(float line_distance);

    /// How much the brightness changes, from 0 to 1.
    void set_flicker(float flicker);

    /// How many stripes slip in a disturbance. 0 turns the disturbances off.
    void         set_glitch(float glitch);

    const Vec3f& color() const {
        return color_;
    }
    float intensity() const {
        return intensity_;
    }
    float coverage() const {
        return coverage_;
    }
    float line_distance() const {
        return line_distance_;
    }
    float flicker() const {
        return flicker_;
    }
    float glitch() const {
        return glitch_;
    }

    private:
    Vec3f color_ {0.10f, 0.72f, 1.0f};
    float intensity_ {1.0f};
    float coverage_ {0.6f};
    float line_distance_ {0.03f};
    float flicker_ {0.15f};
    float glitch_ {1.0f};
};
