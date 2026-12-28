#include "river_valley.h"

#include "random.h"

#include <algorithm>
#include <cmath>

namespace {

float smooth_step(float low, float high, float value) {
    const float t = std::clamp((value - low) / (high - low), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

}    // namespace

float RiverValley::center(float z) const {
    return 9.0f * std::sin(z * 0.042f) + 6.0f * std::sin(z * 0.019f + 0.6f) - 3.4f;
}

float RiverValley::half_width(float z) const {
    return 5.2f + 1.3f * std::sin(z * 0.071f + 1.0f) + 0.6f * std::sin(z * 0.19f);
}

float RiverValley::shore_distance(float x, float z) const {
    const float slope    = (center(z + 0.5f) - center(z - 0.5f));
    const float distance = std::abs(x - center(z)) / std::sqrt(1.0f + slope * slope);
    return distance - half_width(z);
}

float RiverValley::height(float x, float z) const {
    // The noise makes the shore irregular.
    const float shore = shore_distance(x, z) + 2.6f * (layered_noise(x * 0.16f + 50.0f, z * 0.16f, 3) - 0.5f);
    const float bed   = -1.35f + 2.05f * smooth_step(-4.5f, 4.2f, shore);
    const float land  = std::max(shore - 2.5f, 0.0f);

    float       height = bed + 0.045f * land + 26.0f * smooth_step(14.0f, 125.0f, land);
    height += (layered_noise(x * 0.045f + 7.0f, z * 0.045f, 4) - 0.5f) * 5.5f * smooth_step(1.0f, 40.0f, land);
    height += (layered_noise(x * 0.35f, z * 0.35f + 90.0f, 3) - 0.5f) * (0.25f + 0.35f * smooth_step(0.0f, 8.0f, land));
    return height;
}

Vec3f RiverValley::normal(float x, float z) const {
    constexpr float STEP = 0.25f;
    const float     dx   = height(x + STEP, z) - height(x - STEP, z);
    const float     dz   = height(x, z + STEP) - height(x, z - STEP);
    return Vec3f {-dx, 2.0f * STEP, -dz}.normalised();
}
