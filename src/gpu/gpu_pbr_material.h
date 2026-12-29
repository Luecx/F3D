#pragma once

#include "gpu_color_component.h"
#include "gpu_float_component.h"

#include <cstddef>
#include <cstdint>

class PbrMaterial;

/** @brief Mirrors `PbrMaterial` in pbr_material.glsl (std430). */
struct GpuPbrMaterial {
    GpuColorComponent base_color;
    GpuColorComponent emission;
    GpuFloatComponent metallic;
    GpuFloatComponent roughness;
    GpuFloatComponent transmission;
    std::uint64_t     normal_map {0};
    std::uint64_t     padding {0};

    GpuPbrMaterial() = default;
    explicit GpuPbrMaterial(const PbrMaterial& material);
};

static_assert(sizeof(GpuPbrMaterial) == 128);
static_assert(offsetof(GpuPbrMaterial, emission) == 32);
static_assert(offsetof(GpuPbrMaterial, metallic) == 64);
static_assert(offsetof(GpuPbrMaterial, roughness) == 80);
static_assert(offsetof(GpuPbrMaterial, transmission) == 96);
static_assert(offsetof(GpuPbrMaterial, normal_map) == 112);
