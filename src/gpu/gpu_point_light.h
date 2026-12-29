#pragma once

#include "../math/mat.h"

#include <cstddef>
#include <cstdint>

class PointLight;

/** @brief Mirrors `PointLight` in frame.glsl (std430). */
struct GpuPointLight {
    Vec3f         color;
    float         intensity {0.0f};
    Vec3f         position;
    float         radius {0.0f};
    std::uint64_t shadow_map {0};    ///< Bindless handle, 0 means no shadow.
    float         shadow_bias {0.0f};
    float         padding {0.0f};

    GpuPointLight() = default;
    explicit GpuPointLight(const PointLight& light);
};

static_assert(sizeof(GpuPointLight) == 48);
static_assert(offsetof(GpuPointLight, position) == 16);
static_assert(offsetof(GpuPointLight, shadow_map) == 32);
static_assert(offsetof(GpuPointLight, shadow_bias) == 40);
