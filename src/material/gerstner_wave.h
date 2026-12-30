#pragma once

#include "../math/mat.h"

/**
 * @brief One of the waves that add up to the surface of an ocean.
 *
 * A point of the calm water moves on an ellipse: up and down with `amplitude`, along the wave with `push`. Its phase is
 * `dot(wave_vector, position) - frequency * time + phase`, the crest is at phase 0.
 */
struct GerstnerWave {
    Vec2f wave_vector;            ///< Points where the wave moves. Its length is 2 pi / length of the wave.
    float amplitude {0.0f};
    float push {0.0f};            ///< Makes crests sharp and troughs flat.
    float frequency {0.0f};       ///< In radians per second. Long waves are faster.
    float phase {0.0f};
};
