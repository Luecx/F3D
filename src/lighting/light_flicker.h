#pragma once

#include "../ecs/ecs.h"

/** @brief Lets the PointLight of the same entity flicker like a fire. The LightFlickerSystem sets its intensity. */
class LightFlicker : public ecs::ComponentOf<LightFlicker> {
    public:
    float intensity {1.0f};    ///< Average of the light.
    float strength {0.3f};     ///< Largest change relative to the average.
    float speed {1.0f};        ///< 1 suits a campfire.
};
