#include "random.h"

#include <cmath>

namespace {

float hash(int x, int y) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u;
    h               = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>((h ^ (h >> 16)) & 0xffffffu) / 16777216.0f;
}

}    // namespace

float Random::next() {
    state_                   = state_ * 747796405u + 2891336453u;
    const std::uint32_t word = ((state_ >> ((state_ >> 28u) + 4u)) ^ state_) * 277803737u;
    return static_cast<float>(((word >> 22u) ^ word) >> 8u) / 16777216.0f;
}

float smooth_noise(float x, float y) {
    const float floor_x = std::floor(x);
    const float floor_y = std::floor(y);
    const int   ix      = static_cast<int>(floor_x);
    const int   iy      = static_cast<int>(floor_y);
    const auto  fade    = [](float t) { return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); };
    const float u       = fade(x - floor_x);
    const float v       = fade(y - floor_y);
    const float bottom  = hash(ix, iy) * (1.0f - u) + hash(ix + 1, iy) * u;
    const float top     = hash(ix, iy + 1) * (1.0f - u) + hash(ix + 1, iy + 1) * u;
    return bottom * (1.0f - v) + top * v;
}

float layered_noise(float x, float y, int layers) {
    float sum       = 0.0f;
    float total     = 0.0f;
    float amplitude = 1.0f;
    for (int i = 0; i < layers; ++i) {
        sum += amplitude * smooth_noise(x, y);
        total += amplitude;
        amplitude *= 0.5f;
        const float turned = 1.62f * x - 1.21f * y;    // hides the grid
        y                  = 1.21f * x + 1.62f * y + 13.7f;
        x                  = turned;
    }
    return sum / total;
}
