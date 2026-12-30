#pragma once

#include "../ecs/ecs.h"

/** @brief Spreads the fire on all objects that are Burning and have a duration. */
class BurningSystem : public ecs::System {
    protected:
    void process(ecs::ECS* ecs, double delta) override;
};
