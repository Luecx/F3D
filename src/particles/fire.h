#pragma once

#include "../ecs/ecs.h"
#include "../math/transformation.h"
#include "flame.h"

/**
 * @brief The flames of a fire that burns at the Transformation of its entity, for example on a campfire or a torch.
 *
 * It is drawn entirely by its shader, on a few sheets that lie behind each other and face the viewer. It always burns upwards.
 * Sparks and smoke need a ParticleEmitter, light on the surroundings a PointLight.
 */
class Fire : public ecs::ComponentOf<Fire> {
    public:
    bool         enabled {true};
    float        height {1.8f};    ///< Of the longest flames.
    float        radius {0.5f};    ///< At the ground.
    float        speed {1.0f};     ///< How fast the flames rise. 1 suits a campfire.
    float        turbulence {1.0f};    ///< How much they are torn and bent. 0 is a calm candle.
    Vec3f        lean {0.0f, 0.0f, 0.0f};    ///< How far the wind moves the tips. Only x and z are used.
    float        intensity {1.0f};

    /// Prepares the position for the next frame.
    void         update(const Transformation& transform) {
        position_ = transform.global_position();
    }

    Flame flame() const {
        return Flame {position_, height, radius, lean, speed, turbulence, intensity, 1.0f};
    }

    private:
    Vec3f position_ {0.0f, 0.0f, 0.0f};
};
