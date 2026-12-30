#include "gpu_particle_settings.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

GpuParticleSettings::GpuParticleSettings(const ParticleSettings& settings, const Vec3f& position, const Vec3f& direction)
    : position(position)
    , radius(settings.radius)
    , direction(direction)
    , cos_spread(std::cos(settings.spread_deg * 3.14159265f / 180.0f))
    , acceleration(settings.acceleration)
    , drag(settings.drag)
    , wind(settings.wind)
    , turbulence(settings.turbulence)
    , turbulence_size(std::max(settings.turbulence_size, 1e-3f))
    , speed(settings.speed)
    , speed_variation(settings.speed_variation)
    , lifetime(settings.lifetime)
    , lifetime_variation(settings.lifetime_variation)
    , size_variation(settings.size_variation)
    , stretch(settings.stretch)
    , fraying(settings.fraying)
    , coverage(settings.coverage)
    , softness(std::max(settings.softness, 1e-3f))
    , lit(settings.lit ? 1 : 0)
    , is_flame(settings.shape == ParticleShape::Flame ? 1 : 0) {
    for (std::size_t i = 0; i < settings.keys.size(); ++i) {
        keys[i] = GpuParticleKey(settings.keys[i]);
    }
}
