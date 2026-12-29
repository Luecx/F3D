#pragma once

#include "../ecs/ecs.h"
#include "reflection_map.h"
#include "reflection_source.h"

#include <memory>

/**
 * @brief Lets the PBR materials of an entity mirror their surroundings. Without it they only show a simple gradient.
 *
 * How strong and how sharp the image is follows from metallic and roughness of the material.
 *
 * The image of ReflectionSource::World is only exact for the center of the entity: that is the middle of the box around
 * all its instances, which share the image. Other entities with a Reflection show the sky in it. Glass is missing.
 */
class Reflection : public ecs::ComponentOf<Reflection> {
    public:
    explicit Reflection(ReflectionSource source = ReflectionSource::Sky)
        : source(source) {}

    ReflectionSource source;
    int              resolution {256};    ///< Of each of the six sides. Only for ReflectionSource::World.

    /// Water and clouds always move. If this is on, the image follows them, which costs one side per frame. Otherwise
    /// it only changes with the objects, lights and materials.
    bool             follows_time {false};

    /// Prepares the image for the next frame.
    void             update();

    /// The own image or nullptr if only the sky is mirrored.
    ReflectionMap*   map() const {
        return map_.get();
    }

    private:
    std::unique_ptr<ReflectionMap> map_;
};
