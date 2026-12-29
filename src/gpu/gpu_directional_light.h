#pragma once

#include "../math/mat.h"

#include <cstddef>
#include <cstdint>

class DirectionalLight;

/** @brief Mirrors `DirectionalLight` in frame.glsl (std430, row_major). */
struct GpuDirectionalLight {
    Vec3f         color;
    float         intensity {0.0f};
    Vec3f         direction;
    float         shadow_bias {0.0f};
    Mat4f         view_projection;
    std::uint64_t shadow_map {0};    ///< Bindless handle, 0 means no shadow.
    float         shadow_texel_size {0.0f};
    float         padding {0.0f};

    GpuDirectionalLight() = default;
    explicit GpuDirectionalLight(const DirectionalLight& light);
};

static_assert(sizeof(GpuDirectionalLight) == 112);
static_assert(offsetof(GpuDirectionalLight, direction) == 16);
static_assert(offsetof(GpuDirectionalLight, view_projection) == 32);
static_assert(offsetof(GpuDirectionalLight, shadow_map) == 96);
static_assert(offsetof(GpuDirectionalLight, shadow_texel_size) == 104);
