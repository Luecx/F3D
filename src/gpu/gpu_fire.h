#pragma once

#include "../math/mat.h"
#include "../particles/fire.h"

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
    float padding {0.0f};

    GpuFire() = default;
    explicit GpuFire(const Fire& fire)
        : position(fire.position())
        , height(fire.height)
        , lean(fire.lean)
        , radius(fire.radius)
        , speed(fire.speed)
        , turbulence(fire.turbulence)
        , intensity(fire.intensity) {}
};

static_assert(sizeof(GpuFire) == 48);
static_assert(offsetof(GpuFire, lean) == 16);
static_assert(offsetof(GpuFire, speed) == 32);
