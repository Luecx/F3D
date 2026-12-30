#pragma once

#include "../ecs/ecs.h"
#include "../math/transformation.h"

/** @brief The glowing jet of an engine at the Transformation of its entity. Smoke and sparks need a ParticleEmitter. */
class JetFlame : public ecs::ComponentOf<JetFlame> {
    public:
    bool         enabled {true};
    Vec3f        direction {0.0f, 0.0f, 1.0f};    ///< Where the jet blows, relative to the Transformation.
    float        length {4.0f};
    float        radius {0.4f};                      ///< At the nozzle.
    Vec3f        core_color {1.0f, 0.7f, 0.5f};      ///< Linear, may be brighter than 1.
    Vec3f        edge_color {0.05f, 0.16f, 1.0f};    ///< Linear, may be brighter than 1.
    float        intensity {3.0f};
    float        shock_distance {0.7f};    ///< Between the bright spots in a jet that is faster than sound. 0 for none.

    /// Prepares position and direction for the next frame.
    void         update(const Transformation& transform);

    const Vec3f& position() const {
        return position_;
    }
    const Vec3f& world_direction() const {
        return world_direction_;
    }

    private:
    Vec3f position_ {0.0f, 0.0f, 0.0f};
    Vec3f world_direction_ {0.0f, 0.0f, 1.0f};
};
