#pragma once

#include "../math/mat.h"

/** @brief How a particle looks at one moment of its life. Between two keys everything changes evenly. */
struct ParticleKey {
    float time {0.0f};    ///< 0 is the birth, 1 the end.
    float size {0.1f};    ///< Diameter.
    Vec4f color {1.0f, 1.0f, 1.0f, 1.0f};    ///< Linear, may be brighter than 1. Alpha is the density.
};
