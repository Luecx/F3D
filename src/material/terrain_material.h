#pragma once

#include "material.h"
#include "texture_layer.h"

/**
 * @brief Ground that chooses between four layers on its own.
 *
 * Rock covers steep places, pebbles everything close to the water and below it. The rest is a mix of grass and
 * litter. The textures are projected from above, rock from three sides, so meshes need no uv coordinates.
 */
class TerrainMaterial : public Material {
    public:
    TerrainMaterial() = default;

    MaterialType type() const override {
        return MaterialType::Terrain;
    }
    bool is_transparent() const override {
        return false;
    }
    std::vector<ResourceHandle<TextureResource>> textures() const override;

    void                                         set_grass(TextureLayer layer);
    void                                         set_litter(TextureLayer layer);
    void                                         set_rock(TextureLayer layer);
    void                                         set_pebbles(TextureLayer layer);

    /// Length of a texture in the world.
    void set_texture_size(float size);

    /// Height of the water. Ground close to it is wet, ground below it shows caustics.
    void set_water_level(float level);

    /// From this height above the water on there are no pebbles any more.
    void set_shore_height(float height);

    /// The slope at which rock appears, 0 is flat and 1 vertical.
    void set_rock_slope(float slope);

    /// 0 is only litter, 1 only grass.
    void                set_grass_amount(float amount);

    const TextureLayer& grass() const {
        return grass_;
    }
    const TextureLayer& litter() const {
        return litter_;
    }
    const TextureLayer& rock() const {
        return rock_;
    }
    const TextureLayer& pebbles() const {
        return pebbles_;
    }
    float texture_size() const {
        return texture_size_;
    }
    float water_level() const {
        return water_level_;
    }
    float shore_height() const {
        return shore_height_;
    }
    float rock_slope() const {
        return rock_slope_;
    }
    float grass_amount() const {
        return grass_amount_;
    }

    private:
    TextureLayer grass_;
    TextureLayer litter_;
    TextureLayer rock_;
    TextureLayer pebbles_;
    float        texture_size_ {3.0f};
    float        water_level_ {-1e6f};
    float        shore_height_ {0.3f};
    float        rock_slope_ {0.35f};
    float        grass_amount_ {0.5f};
};
