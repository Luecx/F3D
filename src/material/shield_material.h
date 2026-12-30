#pragma once

#include "../math/mat.h"
#include "material.h"

/**
 * @brief A force field: almost invisible, with glowing edges, a pattern of cells and a bright line where something cuts it.
 *
 * Works on a model of any shape and needs no uv coordinates. To protect an object, give a second entity the same model and let the
 * offset lift the shield off its surface. The model should be double-sided and cast no shadows. Give the entity ShieldHits for waves.
 */
class ShieldMaterial : public Material {
    public:
    ShieldMaterial() = default;

    MaterialType type() const override {
        return MaterialType::Shield;
    }
    bool is_transparent() const override {
        return false;    // drawn in its own pass, not by the RendererTransparent
    }
    std::vector<ResourceHandle<TextureResource>> textures() const override {
        return {};
    }

    /// Color of everything that glows.
    void set_color(const Vec3f& color);

    /// Brightness of everything that glows.
    void set_intensity(float intensity);

    /// How visible the edges of the cells are. 0 hides them.
    void set_pattern(float pattern);

    /// Width of a cell in meters.
    void set_cell_size(float cell_size);

    /// How far the shield lies above the surface of the model, in meters. Should be some times the line width if the object is there, too.
    void set_offset(float offset);

    /// Width of the line where something cuts the shield, in meters.
    void set_line_width(float line_width);

    /// How much the shield bends what is behind it. 0 does not.
    void set_distortion(float distortion);

    /// How fast the wave of a hit runs over the shield, in meters per second.
    void         set_wave_speed(float wave_speed);

    const Vec3f& color() const {
        return color_;
    }
    float intensity() const {
        return intensity_;
    }
    float pattern() const {
        return pattern_;
    }
    float cell_size() const {
        return cell_size_;
    }
    float offset() const {
        return offset_;
    }
    float line_width() const {
        return line_width_;
    }
    float distortion() const {
        return distortion_;
    }
    float wave_speed() const {
        return wave_speed_;
    }

    private:
    Vec3f color_ {0.10f, 0.72f, 1.0f};
    float intensity_ {1.0f};
    float pattern_ {1.0f};
    float cell_size_ {0.36f};
    float offset_ {0.0f};
    float line_width_ {0.05f};
    float distortion_ {1.0f};
    float wave_speed_ {4.5f};
};
