#pragma once

#include <cstdint>

struct TextureLayer;

/** @brief Mirrors `TextureLayer` in terrain_material.glsl (std430). Handles are 0 if there is no texture. */
struct GpuTextureLayer {
    std::uint64_t albedo {0};
    std::uint64_t normal {0};

    GpuTextureLayer() = default;
    explicit GpuTextureLayer(const TextureLayer& layer);
};

static_assert(sizeof(GpuTextureLayer) == 16);
