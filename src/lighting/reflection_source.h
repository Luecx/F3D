#pragma once

/** @brief What an entity with a Reflection mirrors. */
enum class ReflectionSource {
    Sky,     ///< Only the sky. All entities share one image, so it costs almost nothing.
    World    ///< Everything around the entity. It gets an image of its own, for which the scene is drawn again.
};
