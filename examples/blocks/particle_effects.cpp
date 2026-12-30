#include "particle_effects.h"

ParticleSettings campfire_flames() {
    // Few large tongues, because many small ones would mix to a single yellow cloud
    ParticleSettings flames;
    flames.shape              = ParticleShape::Flame;
    flames.rate               = 34.0f;
    flames.lifetime           = 0.75f;
    flames.lifetime_variation = 0.4f;
    flames.radius             = 0.24f;
    flames.spread_deg         = 6.0f;
    flames.speed              = 0.9f;
    flames.acceleration       = Vec3f {0.0f, 2.6f, 0.0f};    // hot air rises
    flames.drag               = 1.0f;
    flames.wind               = Vec3f {0.15f, 0.0f, 0.1f};
    flames.turbulence         = 3.0f;
    flames.turbulence_size    = 1.2f;
    flames.keys               = {ParticleKey {0.0f, 0.50f, {2.6f, 1.15f, 0.16f, 0.0f}},
                                 ParticleKey {0.2f, 0.85f, {2.6f, 0.95f, 0.10f, 0.8f}},
                                 ParticleKey {0.6f, 0.65f, {2.2f, 0.55f, 0.04f, 0.7f}},
                                 ParticleKey {1.0f, 0.25f, {1.0f, 0.12f, 0.0f, 0.0f}}};
    flames.size_variation     = 0.4f;
    flames.stretch            = 0.32f;
    flames.coverage           = 0.75f;    // only adding light would leave no color in front of a bright sky
    flames.softness           = 0.08f;
    return flames;
}

ParticleSettings campfire_sparks() {
    ParticleSettings sparks;
    sparks.rate               = 35.0f;
    sparks.lifetime           = 1.6f;
    sparks.lifetime_variation = 0.6f;
    sparks.radius             = 0.25f;
    sparks.spread_deg         = 25.0f;
    sparks.speed              = 1.6f;
    sparks.speed_variation    = 0.6f;
    sparks.acceleration       = Vec3f {0.0f, 1.2f, 0.0f};
    sparks.drag               = 0.8f;
    sparks.wind               = Vec3f {0.4f, 0.0f, 0.2f};
    sparks.turbulence         = 9.0f;
    sparks.turbulence_size    = 0.8f;
    sparks.keys               = {ParticleKey {0.0f, 0.012f, {14.0f, 6.0f, 1.5f, 1.0f}},
                                 ParticleKey {0.3f, 0.011f, {12.0f, 4.0f, 0.7f, 1.0f}},
                                 ParticleKey {0.7f, 0.009f, {7.0f, 1.5f, 0.2f, 1.0f}},
                                 ParticleKey {1.0f, 0.006f, {2.0f, 0.2f, 0.0f, 0.0f}}};
    sparks.stretch            = 0.045f;    // like the streaks of a photo
    sparks.coverage           = 0.3f;
    sparks.softness           = 0.02f;
    return sparks;
}

ParticleSettings campfire_smoke() {
    ParticleSettings smoke;
    smoke.rate               = 22.0f;
    smoke.lifetime           = 5.0f;
    smoke.radius             = 0.2f;
    smoke.spread_deg         = 10.0f;
    smoke.speed              = 1.2f;
    smoke.acceleration       = Vec3f {0.0f, 0.9f, 0.0f};
    smoke.drag               = 0.7f;
    smoke.wind               = Vec3f {0.8f, 0.0f, 0.35f};
    smoke.turbulence         = 1.0f;
    smoke.turbulence_size    = 2.5f;
    smoke.keys               = {ParticleKey {0.0f, 0.3f, {0.08f, 0.075f, 0.07f, 0.0f}},
                                ParticleKey {0.2f, 0.8f, {0.13f, 0.125f, 0.12f, 0.15f}},
                                ParticleKey {0.5f, 1.5f, {0.18f, 0.18f, 0.185f, 0.11f}},
                                ParticleKey {1.0f, 2.8f, {0.25f, 0.255f, 0.265f, 0.0f}}};
    smoke.fraying            = 0.6f;
    smoke.lit                = true;
    return smoke;
}

ParticleSettings engine_sparks() {
    ParticleSettings sparks;
    sparks.rate               = 160.0f;
    sparks.lifetime           = 0.6f;
    sparks.lifetime_variation = 0.6f;
    sparks.radius             = 0.25f;
    sparks.direction          = Vec3f {0.0f, 0.0f, 1.0f};
    sparks.spread_deg         = 9.0f;
    sparks.speed              = 15.0f;
    sparks.speed_variation    = 0.4f;
    sparks.acceleration       = Vec3f {0.0f, -9.81f, 0.0f};
    sparks.drag               = 1.2f;
    sparks.turbulence         = 25.0f;
    sparks.turbulence_size    = 1.2f;
    sparks.keys               = {ParticleKey {0.0f, 0.035f, {14.0f, 9.0f, 5.0f, 1.0f}},
                                 ParticleKey {0.3f, 0.035f, {13.0f, 6.0f, 1.6f, 1.0f}},
                                 ParticleKey {0.7f, 0.025f, {9.0f, 2.2f, 0.3f, 1.0f}},
                                 ParticleKey {1.0f, 0.015f, {3.0f, 0.3f, 0.0f, 0.0f}}};
    sparks.stretch            = 0.025f;
    sparks.coverage           = 0.3f;
    sparks.softness           = 0.02f;
    return sparks;
}

ParticleSettings engine_smoke() {
    ParticleSettings smoke;
    smoke.rate               = 90.0f;
    smoke.lifetime           = 3.0f;
    smoke.radius             = 0.3f;
    smoke.direction          = Vec3f {0.0f, 0.0f, 1.0f};
    smoke.spread_deg         = 6.0f;
    smoke.speed              = 17.0f;
    smoke.speed_variation    = 0.15f;
    smoke.acceleration       = Vec3f {0.0f, 0.8f, 0.0f};
    smoke.drag               = 2.2f;
    smoke.wind               = Vec3f {0.8f, 0.0f, 0.35f};
    smoke.turbulence         = 5.0f;
    smoke.turbulence_size    = 2.5f;
    smoke.keys               = {ParticleKey {0.0f, 0.4f, {0.30f, 0.30f, 0.31f, 0.0f}},
                                ParticleKey {0.12f, 0.9f, {0.33f, 0.33f, 0.34f, 0.0f}},
                                ParticleKey {0.35f, 1.9f, {0.36f, 0.36f, 0.375f, 0.13f}},
                                ParticleKey {1.0f, 3.6f, {0.42f, 0.425f, 0.44f, 0.0f}}};
    smoke.fraying            = 0.6f;
    smoke.lit                = true;
    return smoke;
}
