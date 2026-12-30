#pragma once

#include "../math/mat.h"
#include "material.h"

/**
 * @brief A river: flowing water that mirrors its surroundings and shows the ground.
 *
 * The uv coordinates of the mesh are lengths in the world: v runs along the river, u across it. The waves move
 * towards positive v.
 */
class WaterMaterial : public Material {
    public:
    WaterMaterial() = default;

    MaterialType type() const override {
        return MaterialType::Water;
    }
    bool is_transparent() const override {
        return false;    // drawn in its own pass, not by the RendererTransparent
    }
    std::vector<ResourceHandle<TextureResource>> textures() const override {
        return {};
    }

    /// How much of each color the water swallows per unit of length.
    void set_absorption(const Vec3f& absorption);

    /// Color of deep water in white light.
    void set_scatter_color(const Vec3f& color);

    /// Slope of the waves. 0 is a mirror.
    void set_wave_strength(float strength);

    /// Length of the largest waves.
    void         set_wave_length(float length);
    void         set_flow_speed(float speed);

    /// 0 is no foam, 1 a lot of foam at the shore.
    void         set_foam(float foam);

    const Vec3f& absorption() const {
        return absorption_;
    }
    const Vec3f& scatter_color() const {
        return scatter_color_;
    }
    float wave_strength() const {
        return wave_strength_;
    }
    float wave_length() const {
        return wave_length_;
    }
    float flow_speed() const {
        return flow_speed_;
    }
    float foam() const {
        return foam_;
    }

    private:
    Vec3f absorption_ {0.55f, 0.22f, 0.26f};
    Vec3f scatter_color_ {0.03f, 0.07f, 0.05f};
    float wave_strength_ {0.12f};
    float wave_length_ {2.0f};
    float flow_speed_ {0.7f};
    float foam_ {0.5f};
};
