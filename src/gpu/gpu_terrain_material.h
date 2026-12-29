#pragma once

#include "gpu_texture_layer.h"

#include <cstddef>

class TerrainMaterial;

/** @brief Mirrors `TerrainMaterial` in terrain_material.glsl (std430). */
struct GpuTerrainMaterial {
    GpuTextureLayer grass;
    GpuTextureLayer litter;
    GpuTextureLayer rock;
    GpuTextureLayer pebbles;
    float           texture_size {1.0f};
    float           water_level {0.0f};
    float           shore_height {0.0f};
    float           rock_slope {0.0f};
    float           grass_amount {0.0f};
    float           padding[3] {};

    GpuTerrainMaterial() = default;
    explicit GpuTerrainMaterial(const TerrainMaterial& material);
};

static_assert(sizeof(GpuTerrainMaterial) == 96);
static_assert(offsetof(GpuTerrainMaterial, texture_size) == 64);
static_assert(offsetof(GpuTerrainMaterial, grass_amount) == 80);
