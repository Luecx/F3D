#include "gpu_environment.h"

#include "../scene/environment.h"

GpuEnvironment::GpuEnvironment(const Environment& environment)
    : zenith_color(environment.zenith_color)
    , cloud_cover(environment.cloud_cover)
    , horizon_color(environment.horizon_color)
    , fog_density(environment.fog_density)
    , ambient_sky(environment.ambient_sky)
    , fog_falloff(environment.fog_falloff)
    , ambient_ground(environment.ambient_ground)
    , exposure(environment.exposure)
    , sky_visible(environment.sky_visible ? 1u : 0u)
    , light_shafts(environment.light_shafts)
    , ambient_occlusion(environment.ambient_occlusion)
    , ambient_occlusion_radius(environment.ambient_occlusion_radius)
    , bloom(environment.bloom)
    , bloom_threshold(environment.bloom_threshold) {}
