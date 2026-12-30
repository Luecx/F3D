#pragma once

#include "../material/ocean_material.h"
#include "gpu_gerstner_wave.h"

#include <cstddef>

/** @brief Mirrors `OceanMaterial` in ocean_material.glsl (std430). */
struct GpuOceanMaterial {
    float           absorption[3] {};
    float           wave_height {0.0f};
    float           scatter_color[3] {};
    float           ripple_strength {0.0f};
    float           wind_direction[2] {1.0f, 0.0f};
    float           foam {0.0f};
    float           padding {0.0f};
    GpuGerstnerWave waves[OceanMaterial::WAVE_COUNT];

    GpuOceanMaterial() = default;
    explicit GpuOceanMaterial(const OceanMaterial& material);
};

static_assert(sizeof(GpuOceanMaterial) == 48 + OceanMaterial::WAVE_COUNT * sizeof(GpuGerstnerWave));
static_assert(offsetof(GpuOceanMaterial, scatter_color) == 16);
static_assert(offsetof(GpuOceanMaterial, wind_direction) == 32);
static_assert(offsetof(GpuOceanMaterial, waves) == 48);
