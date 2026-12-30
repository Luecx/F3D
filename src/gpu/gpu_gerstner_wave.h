#pragma once

#include <cstddef>

struct GerstnerWave;

/** @brief Mirrors `GerstnerWave` in ocean_material.glsl (std430). */
struct GpuGerstnerWave {
    float wave_vector[2] {};
    float amplitude {0.0f};
    float push {0.0f};
    float frequency {0.0f};
    float phase {0.0f};
    float length {1.0f};
    float padding {0.0f};

    GpuGerstnerWave() = default;
    explicit GpuGerstnerWave(const GerstnerWave& wave);
};

static_assert(sizeof(GpuGerstnerWave) == 32);
static_assert(offsetof(GpuGerstnerWave, frequency) == 16);
