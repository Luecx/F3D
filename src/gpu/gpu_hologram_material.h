#pragma once

#include <cstddef>

class HologramMaterial;

/** @brief Mirrors `HologramMaterial` in hologram_material.glsl (std430). */
struct GpuHologramMaterial {
    float color[3] {};
    float intensity {0.0f};
    float coverage {0.0f};
    float line_distance {0.0f};
    float flicker {0.0f};
    float glitch {0.0f};

    GpuHologramMaterial() = default;
    explicit GpuHologramMaterial(const HologramMaterial& material);
};

static_assert(sizeof(GpuHologramMaterial) == 32);
static_assert(offsetof(GpuHologramMaterial, intensity) == 12);
