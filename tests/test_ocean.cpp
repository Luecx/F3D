#include "check.h"
#include "material/ocean_material.h"

#include <cmath>

namespace {

float length(const Vec2f& vector) {
    return std::hypot(vector[0], vector[1]);
}

/// Four times the standard deviation, as seen by an observer.
float height_of(const OceanMaterial::Waves& waves) {
    float variance = 0.0f;
    for (const GerstnerWave& wave : waves) {
        variance += 0.5f * wave.amplitude * wave.amplitude;
    }
    return 4.0f * std::sqrt(variance);
}

void test_waves_have_the_requested_shape() {
    OceanMaterial ocean;
    ocean.set_wave_height(1.6f);
    ocean.set_wave_length(30.0f);
    ocean.set_choppiness(1.0f);
    const auto waves = ocean.waves();
    CHECK(std::abs(height_of(waves) - 1.6f) < 1e-3f);

    float slope = 0.0f;
    for (const GerstnerWave& wave : waves) {
        CHECK(2.0f * 3.14159f / length(wave.wave_vector) < 30.0f * 1.1f);
        slope += wave.push * length(wave.wave_vector);
    }
    CHECK(std::abs(slope - 1.0f) < 1e-3f);    // the surface just does not fold over
}

void test_waves_run_with_the_wind() {
    OceanMaterial ocean;
    ocean.set_wind_direction(Vec2f {0.0f, -5.0f});
    const auto waves = ocean.waves();
    Vec2f      sum {0.0f, 0.0f};
    for (const GerstnerWave& wave : waves) {
        sum = Vec2f {sum[0] + wave.wave_vector[0] / length(wave.wave_vector), sum[1] + wave.wave_vector[1] / length(wave.wave_vector)};
    }
    CHECK(sum[1] < -0.5f * OceanMaterial::WAVE_COUNT);
    CHECK(std::abs(sum[0]) < 0.3f * OceanMaterial::WAVE_COUNT);
}

void test_calm_ocean_is_flat() {
    OceanMaterial ocean;
    ocean.set_wave_height(0.0f);
    for (const GerstnerWave& wave : ocean.waves()) {
        CHECK(wave.amplitude == 0.0f);
        CHECK(wave.push == 0.0f);
    }
}

}    // namespace

int main() {
    test_waves_have_the_requested_shape();
    test_waves_run_with_the_wind();
    test_calm_ocean_is_flat();
    return check::result();
}
