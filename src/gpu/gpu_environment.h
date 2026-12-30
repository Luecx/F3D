#pragma once

#include "../math/mat.h"

#include <cstddef>
#include <cstdint>

struct Environment;

/** @brief Mirrors `Environment` in frame.glsl (std430). */
struct GpuEnvironment {
    Vec3f         zenith_color;
    float         cloud_cover {0.0f};
    Vec3f         horizon_color;
    float         fog_density {0.0f};
    Vec3f         ambient_sky;
    float         fog_falloff {0.0f};
    Vec3f         ambient_ground;
    float         exposure {1.0f};
    std::uint32_t sky_visible {0};
    float         light_shafts {0.0f};
    float         ambient_occlusion {0.0f};
    float         ambient_occlusion_radius {1.0f};
    float         bloom {0.0f};
    float         bloom_threshold {1.0f};
    float         padding[2] {};

    GpuEnvironment() = default;
    explicit GpuEnvironment(const Environment& environment);
};

static_assert(sizeof(GpuEnvironment) == 96);
static_assert(offsetof(GpuEnvironment, horizon_color) == 16);
static_assert(offsetof(GpuEnvironment, exposure) == 60);
static_assert(offsetof(GpuEnvironment, light_shafts) == 68);
static_assert(offsetof(GpuEnvironment, ambient_occlusion_radius) == 76);
static_assert(offsetof(GpuEnvironment, bloom) == 80);
