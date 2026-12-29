#pragma once

#include "../ecs/ecs.h"

/**
 * @brief Shows the image of a View on all unlit parts of the entity's model.
 *
 * The uv coordinates go from 0 to 1 over the image, starting at the lower left corner. Several displays can show the
 * same view.
 */
struct Display : public ecs::ComponentOf<Display> {
    explicit Display(ecs::EntityID view)
        : view(view) {}

    ecs::EntityID view;    ///< Entity with a View. May be the entity itself, as for portals.
};
