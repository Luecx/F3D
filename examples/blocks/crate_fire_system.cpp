#include "crate_fire_system.h"

#include "lighting/light_flicker.h"
#include "particles/burning.h"
#include "particles/particle_emitter.h"

void CrateFireSystem::process(ecs::ECS* ecs, double /*delta*/) {
    const float amount                             = (*ecs)[crate_].get<Burning>()->amount;
    (*ecs)[light_].get<LightFlicker>()->intensity  = 26.0f * amount;
    (*ecs)[smoke_].get<ParticleEmitter>()->enabled = amount > 0.25f;
}
