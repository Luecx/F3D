#pragma once

#include "ecs/ecs.h"

/** @brief Lets the light and the smoke of a burning crate grow with its fire. */
class CrateFireSystem : public ecs::System {
    public:
    CrateFireSystem(ecs::EntityID crate, ecs::EntityID light, ecs::EntityID smoke)
        : crate_(crate)
        , light_(light)
        , smoke_(smoke) {}

    protected:
    void process(ecs::ECS* ecs, double delta) override;

    private:
    ecs::EntityID crate_;
    ecs::EntityID light_;
    ecs::EntityID smoke_;
};
