#pragma once

#include "../math/mat.h"
#include "../particles/particle_settings.h"
#include "gpu_particle_key.h"

#include <cstddef>
#include <cstdint>

/** @brief Mirrors `ParticleSettings` in particle.glsl (std430). */
struct GpuParticleSettings {
    Vec3f          position;
    float          radius {0.0f};
    Vec3f          direction;
    float          cos_spread {1.0f};
    Vec3f          acceleration;
    float          drag {0.0f};
    Vec3f          wind;
    float          turbulence {0.0f};
    float          turbulence_size {1.0f};
    float          speed {0.0f};
    float          speed_variation {0.0f};
    float          lifetime {0.0f};
    float          lifetime_variation {0.0f};
    float          size_variation {0.0f};
    float          stretch {0.0f};
    float          fraying {0.0f};
    float          coverage {0.0f};
    float          softness {0.0f};
    std::uint32_t  lit {0};
    std::uint32_t  is_flame {0};
    GpuParticleKey keys[ParticleSettings::KEY_COUNT];

    GpuParticleSettings() = default;

    /// @param position, direction In world space.
    GpuParticleSettings(const ParticleSettings& settings, const Vec3f& position, const Vec3f& direction);
};

static_assert(sizeof(GpuParticleSettings) == 112 + ParticleSettings::KEY_COUNT * sizeof(GpuParticleKey));
static_assert(offsetof(GpuParticleSettings, direction) == 16);
static_assert(offsetof(GpuParticleSettings, wind) == 48);
static_assert(offsetof(GpuParticleSettings, turbulence_size) == 64);
static_assert(offsetof(GpuParticleSettings, lifetime_variation) == 80);
static_assert(offsetof(GpuParticleSettings, lit) == 104);
static_assert(offsetof(GpuParticleSettings, is_flame) == 108);
static_assert(offsetof(GpuParticleSettings, keys) == 112);
