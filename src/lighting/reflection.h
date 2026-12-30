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
 * all its instances, which share the image and do not see each other. Other entities with a Reflection show their last
 * image in it, so mirrors that face each other gain a level with every frame. Glass is missing.
 */
class Reflection : public ecs::ComponentOf<Reflection> {
    public:
    explicit Reflection(ReflectionSource source = ReflectionSource::Sky)
        : source(source) {}

    ReflectionSource source;
    int              resolution {256};    ///< Of each of the six sides. Only for ReflectionSource::World.

    /// How many of the six sides are drawn again in every frame. Fewer are cheaper, but the image lags behind and its
    /// sides show different moments. Only for ReflectionSource::World.
    int              faces_per_frame {6};

    /// Prepares the image for the next frame.
    void             update();

    /// The own image or nullptr if only the sky is mirrored.
    ReflectionMap*   map() const {
        return map_.get();
    }

    private:
    std::unique_ptr<ReflectionMap> map_;
};
