#include "terrain_material.h"

#include <utility>

std::vector<ResourceHandle<TextureResource>> TerrainMaterial::textures() const {
    std::vector<ResourceHandle<TextureResource>> result;
    for (const TextureLayer* layer : {&grass_, &litter_, &rock_, &pebbles_}) {
        for (const auto* texture : {&layer->albedo, &layer->normal}) {
            if (*texture) {
                result.push_back(*texture);
            }
        }
    }
    return result;
}

void TerrainMaterial::set_grass(TextureLayer layer) {
    grass_ = std::move(layer);
    mark_changed();
}

void TerrainMaterial::set_litter(TextureLayer layer) {
    litter_ = std::move(layer);
    mark_changed();
}

void TerrainMaterial::set_rock(TextureLayer layer) {
    rock_ = std::move(layer);
    mark_changed();
}

void TerrainMaterial::set_pebbles(TextureLayer layer) {
    pebbles_ = std::move(layer);
    mark_changed();
}

void TerrainMaterial::set_texture_size(float size) {
    texture_size_ = size;
    mark_changed();
}

void TerrainMaterial::set_water_level(float level) {
    water_level_ = level;
    mark_changed();
}

void TerrainMaterial::set_shore_height(float height) {
    shore_height_ = height;
    mark_changed();
}

void TerrainMaterial::set_rock_slope(float slope) {
    rock_slope_ = slope;
    mark_changed();
}

void TerrainMaterial::set_grass_amount(float amount) {
    grass_amount_ = amount;
    mark_changed();
}
