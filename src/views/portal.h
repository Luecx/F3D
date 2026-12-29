#pragma once

#include "../ecs/ecs.h"
#include "../math/mat.h"

/**
 * @brief Turns the View of an entity into an opening, through which one looks out of another portal.
 *
 * The Transformation of the entity is the center of the opening: x points to the right, y up and z out of its front.
 * Only the front shows something. To be seen, the entity needs a flat model with the same size and a Display of its own View.
 *
 * The image is right for the active camera. Everything else that sees the portal, such as the portal itself in its own
 * image, shows it like a picture on a wall.
 */
struct Portal : public ecs::ComponentOf<Portal> {
    Portal(ecs::EntityID exit, const Vec2f& size)
        : exit(exit)
        , size(size) {}

    ecs::EntityID exit;    ///< Entity with a Transformation. One looks out of its front.
    Vec2f         size;    ///< Width and height of the opening.
    float         visible_distance {3000.0f};    ///< How far one can see behind the exit.
};
