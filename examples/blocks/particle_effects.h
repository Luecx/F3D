#pragma once

#include "particles/particle_settings.h"

// Settings of the campfire and the engine in the block scene. Colors above 1 glow.

ParticleSettings campfire_flames();
ParticleSettings campfire_sparks();
ParticleSettings campfire_smoke();

/// Both blow along the z axis, like a JetFlame.
ParticleSettings engine_sparks();
ParticleSettings engine_smoke();
