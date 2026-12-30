#include "light_flicker_system.h"

#include "light_flicker.h"
#include "point_light.h"

#include <cmath>

void LightFlickerSystem::process(ecs::ECS* ecs, double delta) {
    time_ += delta;
    for (auto& entity : ecs->each<LightFlicker, PointLight>()) {
        const auto&  flicker = *entity.get<LightFlicker>();
        // Three waves whose lengths do not fit together never repeat visibly. The id keeps lights apart.
        const double t       = time_ * flicker.speed + 17.3 * static_cast<double>(entity.id().id);
        const double wave    = 0.5 * std::sin(7.1 * t) + 0.3 * std::sin(12.7 * t + 1.9) + 0.2 * std::sin(23.3 * t + 0.7);
        entity.get<PointLight>()->intensity = flicker.intensity * static_cast<float>(1.0 + flicker.strength * wave);
    }
}
