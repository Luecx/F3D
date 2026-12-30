#pragma once

#include "../math/mat.h"
#include "particle_key.h"
#include "particle_shape.h"

#include <array>

/**
 * @brief Everything that makes fire, smoke or sparks out of particles.
 *
 * Lengths are in world units, times in seconds. A variation is the part of a value that differs from particle to
 * particle: 0.2 means up to 20 % more or less.
 */
struct ParticleSettings {
    static constexpr int KEY_COUNT = 4;

    // Birth
    float                              rate {100.0f};    ///< New particles per second.
    float                              lifetime {1.0f};
    float                              lifetime_variation {0.3f};
    float                              radius {0.0f};                   ///< Of the disc where they start.
    Vec3f                              direction {0.0f, 1.0f, 0.0f};    ///< Relative to the Transformation.
    float                              spread_deg {10.0f};              ///< Largest angle to the direction.
    float                              speed {1.0f};
    float                              speed_variation {0.3f};

    // Forces
    Vec3f                              acceleration {0.0f, 0.0f, 0.0f};    ///< Weight points down, buoyancy up.
    float                              drag {0.0f};                        ///< How fast the air takes a particle along, per second.
    Vec3f                              wind {0.0f, 0.0f, 0.0f};            ///< Speed of the air. Needs drag.
    float                              turbulence {0.0f};                  ///< Acceleration by swirls in the air.
    float                              turbulence_size {1.0f};             ///< Of the swirls.

    // Look
    ParticleShape                      shape {ParticleShape::Ball};
    std::array<ParticleKey, KEY_COUNT> keys {};    ///< In the order of their times.
    float                              size_variation {0.3f};
    float                              stretch {0.0f};      ///< Makes a particle longer by the way it moves in this time.
    float                              fraying {0.0f};      ///< 0 is a soft ball, 1 is torn like smoke. Only for ParticleShape::Ball.
    float                              coverage {1.0f};     ///< 0 only adds light like fire, 1 hides what is behind like smoke.
    bool                               lit {false};         ///< Whether the lights of the scene shine on it. Otherwise it glows.
    float                              softness {0.3f};     ///< Fades out at this distance to surfaces.
};
