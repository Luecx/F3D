#pragma once

#include "../math/mat.h"
#include "gerstner_wave.h"
#include "material.h"

#include <array>

/**
 * @brief Open water with high waves that the wind drives.
 *
 * The waves move the vertices. The GPU divides the triangles of the mesh the finer the closer they are, so the mesh is
 * a flat, coarse grid. One triangle becomes at most 64 parts long, so edges of about 16 give fine waves.
 * Neighbouring triangles have to share whole edges, otherwise there are gaps between the waves.
 */
class OceanMaterial : public Material {
    public:
    static constexpr int WAVE_COUNT = 16;
    using Waves                     = std::array<GerstnerWave, WAVE_COUNT>;

    MaterialType type() const override {
        return MaterialType::Ocean;
    }
    bool is_transparent() const override {
        return false;    // drawn in the pass of the water, not by the RendererTransparent
    }
    std::vector<ResourceHandle<TextureResource>> textures() const override {
        return {};
    }

    /// How much of each color the water swallows per unit of length.
    void set_absorption(const Vec3f& absorption);

    /// Color of deep water in white light.
    void set_scatter_color(const Vec3f& color);

    /// Where the wind blows to, as x and z. The length does not matter, but it must not be 0.
    void set_wind_direction(const Vec2f& direction);

    /// From trough to crest, as an observer would estimate it. Single waves are up to twice as high.
    void set_wave_height(float height);

    /// Length of the largest waves.
    void set_wave_length(float length);

    /// 0 are round waves, 1 the sharpest crests that do not fold over.
    void set_choppiness(float choppiness);

    /// Slope of the small waves that are only visible in the light.
    void set_ripple_strength(float strength);

    /// 0 is no foam, 1 a lot of foam on the crests and at the shore.
    void         set_foam(float foam);

    const Vec3f& absorption() const {
        return absorption_;
    }
    const Vec3f& scatter_color() const {
        return scatter_color_;
    }
    const Vec2f& wind_direction() const {
        return wind_direction_;
    }
    float wave_height() const {
        return wave_height_;
    }
    float wave_length() const {
        return wave_length_;
    }
    float choppiness() const {
        return choppiness_;
    }
    float ripple_strength() const {
        return ripple_strength_;
    }
    float foam() const {
        return foam_;
    }

    /// The waves that follow from wind, height and length, the longest one first. Always the same for the same values.
    Waves waves() const;

    private:
    Vec3f absorption_ {0.40f, 0.12f, 0.09f};
    Vec3f scatter_color_ {0.010f, 0.075f, 0.105f};
    Vec2f wind_direction_ {1.0f, 0.0f};
    float wave_height_ {1.0f};
    float wave_length_ {18.0f};
    float choppiness_ {0.8f};
    float ripple_strength_ {0.08f};
    float foam_ {0.5f};
};
