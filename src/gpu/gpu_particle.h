#pragma once

#include "../math/mat.h"

#include <cstddef>

/** @brief Mirrors `Particle` in particle.glsl (std430). Only the ParticleSimulation writes it, all zeros is an empty slot. */
struct GpuParticle {
    Vec3f position {0.0f, 0.0f, 0.0f};
    float age {0.0f};    ///< In seconds.
    Vec3f velocity {0.0f, 0.0f, 0.0f};
    float lifetime {0.0f};    ///< The particle is gone when its age reaches it.
};

static_assert(sizeof(GpuParticle) == 32);
static_assert(offsetof(GpuParticle, velocity) == 16);
static_assert(offsetof(GpuParticle, lifetime) == 28);
