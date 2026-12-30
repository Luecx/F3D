#pragma once

#include "../ecs/ecs.h"

/** @brief Moves the waves on all shields that have ShieldHits. */
class ShieldHitSystem : public ecs::System {
    protected:
    void process(ecs::ECS* ecs, double delta) override;
};
