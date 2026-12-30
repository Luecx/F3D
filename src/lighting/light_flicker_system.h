#pragma once

#include "../ecs/ecs.h"

/** @brief Changes the intensity of all lights with a LightFlicker. */
class LightFlickerSystem : public ecs::System {
    protected:
    void process(ecs::ECS* ecs, double delta) override;

    private:
    double time_ {0.0};
};
