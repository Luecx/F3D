#include "shield_hit_system.h"

#include "shield_hits.h"

void ShieldHitSystem::process(ecs::ECS* ecs, double delta) {
    for (auto& entity : ecs->each<ShieldHits>()) {
        entity.get<ShieldHits>()->advance(static_cast<float>(delta));
    }
}
