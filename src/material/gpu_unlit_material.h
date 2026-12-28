#pragma once

#include "gpu_color_component.h"

class UnlitMaterial;

/** @brief Mirrors `UnlitMaterial` in unlit_material.glsl (std430). */
struct GpuUnlitMaterial {
    GpuColorComponent color;

    GpuUnlitMaterial() = default;
    explicit GpuUnlitMaterial(const UnlitMaterial& material);
};

static_assert(sizeof(GpuUnlitMaterial) == 32);
