#pragma once

#include "../math/mat.h"
#include "../particles/particle_key.h"

#include <cstddef>

/** @brief Mirrors `ParticleKey` in particle.glsl (std430). */
struct GpuParticleKey {
    Vec4f color;
    float time {0.0f};
    float size {0.0f};
    float padding[2] {};

    GpuParticleKey() = default;
    explicit GpuParticleKey(const ParticleKey& key)
        : color(key.color)
        , time(key.time)
        , size(key.size) {}
};

static_assert(sizeof(GpuParticleKey) == 32);
static_assert(offsetof(GpuParticleKey, time) == 16);
