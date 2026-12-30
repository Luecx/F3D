#pragma once

#include <cstddef>

class ShieldMaterial;

/** @brief Mirrors `ShieldMaterial` in shield_material.glsl (std430). */
struct GpuShieldMaterial {
    float color[3] {};
    float intensity {0.0f};
    float pattern {0.0f};
    float line_width {0.0f};
    float distortion {0.0f};
    float wave_speed {0.0f};
    float cell_size {1.0f};
    float offset {0.0f};
    float padding[2] {};

    GpuShieldMaterial() = default;
    explicit GpuShieldMaterial(const ShieldMaterial& material);
};

static_assert(sizeof(GpuShieldMaterial) == 48);
static_assert(offsetof(GpuShieldMaterial, intensity) == 12);
static_assert(offsetof(GpuShieldMaterial, cell_size) == 32);
