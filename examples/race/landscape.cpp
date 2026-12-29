#include "landscape.h"

#include "random.h"

#include <algorithm>
#include <cmath>

float Landscape::distance(float x, float z) const {
    const float outside_x = std::max(std::abs(x - center_[0]) - half_size_[0], 0.0f);
    const float outside_z = std::max(std::abs(z - center_[1]) - half_size_[1], 0.0f);
    return std::hypot(outside_x, outside_z);
}

float Landscape::height(float x, float z) const {
    const float outside = distance(x, z);
    if (outside <= 0.0f) {
        return 0.0f;
    }
    const float t    = std::min(outside / 230.0f, 1.0f);
    const float rise = t * t * (3.0f - 2.0f * t);
    return rise * (14.0f + 95.0f * layered_noise(x * 0.0075f + 11.0f, z * 0.0075f + 5.0f, 4));
}

Vec3f Landscape::normal(float x, float z) const {
    if (distance(x, z) <= 0.0f) {
        return Vec3f {0.0f, 1.0f, 0.0f};
    }
    constexpr float STEP = 0.5f;
    return Vec3f {height(x - STEP, z) - height(x + STEP, z), 2.0f * STEP, height(x, z - STEP) - height(x, z + STEP)}.normalised();
}
