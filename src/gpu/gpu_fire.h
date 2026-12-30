#pragma once

#include "../math/mat.h"
#include "../particles/flame.h"

#include <cstddef>

/** @brief Mirrors `Fire` in fire.glsl (std430). */
struct GpuFire {
    Vec3f position;
    float height {0.0f};
    Vec3f lean;
    float radius {0.0f};
    float speed {0.0f};
    float turbulence {0.0f};
    float intensity {0.0f};
    float foot {1.0f};

    GpuFire() = default;
    explicit GpuFire(const Flame& flame)
        : position(flame.position)
        , height(flame.height)
        , lean(flame.lean)
        , radius(flame.radius)
        , speed(flame.speed)
        , turbulence(flame.turbulence)
        , intensity(flame.intensity)
        , foot(flame.foot) {}
};

static_assert(sizeof(GpuFire) == 48);
static_assert(offsetof(GpuFire, lean) == 16);
static_assert(offsetof(GpuFire, speed) == 32);
