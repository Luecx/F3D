#include "burning_system.h"

#include "burning.h"

#include <algorithm>

void BurningSystem::process(ecs::ECS* ecs, double delta) {
    for (auto& entity : ecs->each<Burning>()) {
        auto& burning = *entity.get<Burning>();
        if (burning.duration > 0.0f) {
            burning.amount = std::min(burning.amount + static_cast<float>(delta) / burning.duration, 1.0f);
        }
    }
}
