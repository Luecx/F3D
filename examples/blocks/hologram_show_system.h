#pragma once

#include "ecs/ecs.h"
#include "math/mat.h"

/** @brief Turns a hologram slowly and lets it build up and vanish again and again. */
class HologramShowSystem : public ecs::System {
    public:
    /// @param hologram An entity with one instance.
    HologramShowSystem(ecs::EntityID hologram, const Vec3f& position, float scale)
        : hologram_(hologram)
        , position_(position)
        , scale_(scale) {}

    protected:
    void process(ecs::ECS* ecs, double delta) override;

    private:
    ecs::EntityID hologram_;
    Vec3f         position_;
    float         scale_;
    double        time_ {0.0};
};
