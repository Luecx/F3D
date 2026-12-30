#include "hologram_show_system.h"

#include "components/instances.h"
#include "math/compose_transform.h"

#include <algorithm>
#include <cmath>

void HologramShowSystem::process(ecs::ECS* ecs, double delta) {
    constexpr double PERIOD  = 14.0;    // seconds
    constexpr double BUILD   = 2.2;
    constexpr double PRESENT = 11.0;    // from here on it vanishes

    time_ += delta;
    const double now       = std::fmod(time_, PERIOD);
    const double built     = now < PRESENT ? now / BUILD : 1.0 - (now - PRESENT) / BUILD;
    const auto   missing   = static_cast<float>(1.0 - std::clamp(built, 0.0, 1.0));
    const auto   yaw       = static_cast<float>(std::fmod(time_ * 28.0, 360.0));

    auto&        instances = *(*ecs)[hologram_].get<Instances>();
    instances.clear();
    const auto id = instances.add(position_, {0.0f, yaw, 0.0f}, {scale_, scale_, scale_});
    instances.set_custom(id, Vec4f {missing, 0.0f, 0.0f, 0.0f});
}
