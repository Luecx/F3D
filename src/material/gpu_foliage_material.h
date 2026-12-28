#pragma once

#include "gpu_color_component.h"

#include <cstddef>

class FoliageMaterial;

/** @brief Mirrors `FoliageMaterial` in foliage_material.glsl (std430). */
struct GpuFoliageMaterial {
    GpuColorComponent color;
    float             translucency[3] {};
    float             roughness {0.0f};

    GpuFoliageMaterial() = default;
    explicit GpuFoliageMaterial(const FoliageMaterial& material);
};

static_assert(sizeof(GpuFoliageMaterial) == 48);
static_assert(offsetof(GpuFoliageMaterial, translucency) == 32);
static_assert(offsetof(GpuFoliageMaterial, roughness) == 44);
