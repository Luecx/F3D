#pragma once

#include <cstdint>

/** @brief Random numbers that are the same with every compiler, so that the scene always looks the same. */
class Random {
    public:
    explicit Random(std::uint32_t seed)
        : state_(seed * 747796405u + 2891336453u) {}

    /// 0 to 1
    float next();
    float between(float low, float high) {
        return low + (high - low) * next();
    }
    int index(int count) {
        return static_cast<int>(next() * static_cast<float>(count)) % count;
    }

    private:
    std::uint32_t state_;
};

/// Smooth noise in the plane, 0 to 1.
float smooth_noise(float x, float y);

/// Several layers of smooth_noise() with more and more detail, 0 to 1.
float layered_noise(float x, float y, int layers);
