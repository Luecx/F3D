#include "ocean_material.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace {

constexpr float PI      = 3.14159265359f;
constexpr float GRAVITY = 9.81f;

/// Numbers in 0..1 that are spread evenly, whatever the count is.
float spread_evenly(int index, float step) {
    return std::fmod(static_cast<float>(index + 1) * step, 1.0f);
}

}    // namespace

void OceanMaterial::set_absorption(const Vec3f& absorption) {
    absorption_ = absorption;
    mark_changed();
}

void OceanMaterial::set_scatter_color(const Vec3f& color) {
    scatter_color_ = color;
    mark_changed();
}

void OceanMaterial::set_wind_direction(const Vec2f& direction) {
    const float length = std::hypot(direction[0], direction[1]);
    assert(length > 0.0f);
    wind_direction_ = Vec2f {direction[0] / length, direction[1] / length};
    mark_changed();
}

void OceanMaterial::set_wave_height(float height) {
    wave_height_ = height;
    mark_changed();
}

void OceanMaterial::set_wave_length(float length) {
    assert(length > 0.0f);
    wave_length_ = length;
    mark_changed();
}

void OceanMaterial::set_choppiness(float choppiness) {
    choppiness_ = choppiness;
    mark_changed();
}

void OceanMaterial::set_ripple_strength(float strength) {
    ripple_strength_ = strength;
    mark_changed();
}

void OceanMaterial::set_foam(float foam) {
    foam_ = foam;
    mark_changed();
}

OceanMaterial::Waves OceanMaterial::waves() const {
    constexpr float SHORTEST = 1.0f / 22.0f;    // relative to the longest wave

    Waves waves;
    float variance = 0.0f;
    for (int i = 0; i < WAVE_COUNT; ++i) {
        const float position = static_cast<float>(i) / (WAVE_COUNT - 1);
        const float length   = wave_length_ * std::pow(SHORTEST, position) * (0.94f + 0.12f * spread_evenly(i, 0.7549f));
        // Long waves follow the wind, short ones run in many directions.
        const float angle    = (spread_evenly(i, 0.6180f) * 2.0f - 1.0f) * (0.55f + 0.75f * position);
        const float number   = 2.0f * PI / length;

        GerstnerWave& wave = waves[static_cast<std::size_t>(i)];
        wave.wave_vector   = Vec2f {(wind_direction_[0] * std::cos(angle) - wind_direction_[1] * std::sin(angle)) * number,
                                    (wind_direction_[0] * std::sin(angle) + wind_direction_[1] * std::cos(angle)) * number};
        wave.amplitude     = length;    // equally steep, the scale follows below
        wave.frequency     = std::sqrt(GRAVITY * number);    // of waves in deep water
        wave.phase         = 2.0f * PI * spread_evenly(i, 0.5698f);
        variance += 0.5f * wave.amplitude * wave.amplitude;
    }

    // Observers see four times the standard deviation as the height of the waves.
    const float scale     = wave_height_ / (4.0f * std::sqrt(variance));
    float       steepness = 0.0f;
    for (GerstnerWave& wave : waves) {
        wave.amplitude *= scale;
        steepness += wave.amplitude * std::hypot(wave.wave_vector[0], wave.wave_vector[1]);
    }
    // The surface folds over where the pushes of all waves add up to a slope of more than 1.
    for (GerstnerWave& wave : waves) {
        wave.push = choppiness_ * wave.amplitude / std::max(steepness, 1e-6f);
    }
    return waves;
}
