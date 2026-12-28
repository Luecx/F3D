#pragma once

#include <cstddef>

class WaterMaterial;

/** @brief Mirrors `WaterMaterial` in water_material.glsl (std430). */
struct GpuWaterMaterial {
    float absorption[3] {};
    float wave_strength {0.0f};
    float scatter_color[3] {};
    float wave_length {1.0f};
    float flow_speed {0.0f};
    float foam {0.0f};
    float padding[2] {};

    GpuWaterMaterial() = default;
    explicit GpuWaterMaterial(const WaterMaterial& material);
};

static_assert(sizeof(GpuWaterMaterial) == 48);
static_assert(offsetof(GpuWaterMaterial, scatter_color) == 16);
static_assert(offsetof(GpuWaterMaterial, flow_speed) == 32);
