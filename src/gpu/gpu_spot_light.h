#pragma once

#include "../math/mat.h"

#include <cstddef>
#include <cstdint>

class SpotLight;

/** @brief Mirrors `SpotLight` in frame.glsl (std430, row_major). */
struct GpuSpotLight {
    Vec3f         color;
    float         intensity {0.0f};
    Vec3f         position;
    float         range {0.0f};
    Vec3f         direction;
    float         cos_inner {0.0f};
    float         cos_outer {0.0f};
    float         shadow_bias {0.0f};
    std::uint64_t shadow_map {0};    ///< Bindless handle, 0 means no shadow.
    Mat4f         view_projection;
    float         shadow_texel_size {0.0f};
    float         padding[3] {};

    GpuSpotLight() = default;
    explicit GpuSpotLight(const SpotLight& light);
};

static_assert(sizeof(GpuSpotLight) == 144);
static_assert(offsetof(GpuSpotLight, position) == 16);
static_assert(offsetof(GpuSpotLight, direction) == 32);
static_assert(offsetof(GpuSpotLight, cos_outer) == 48);
static_assert(offsetof(GpuSpotLight, shadow_map) == 56);
static_assert(offsetof(GpuSpotLight, view_projection) == 64);
static_assert(offsetof(GpuSpotLight, shadow_texel_size) == 128);
