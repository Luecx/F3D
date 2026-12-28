#pragma once

#include "../ecs/ecs.h"
#include "../math/mat.h"
#include "../math/transformation.h"
#include "shadow_map.h"

#include <memory>

/**
 * @brief Light with parallel rays, e.g. the sun. Shines along the negative z axis of its Transformation.
 *
 * The position only matters for the shadow: it covers a box of `shadow_extent` around the light and
 * `shadow_distance` in front of it.
 */
class DirectionalLight : public ecs::ComponentOf<DirectionalLight> {
    public:
    Vec3f color {1.0f, 1.0f, 1.0f};
    float intensity {1.0f};
    bool  enabled {true};

    bool  casts_shadows {true};
    float shadow_distance {50.0f};
    float shadow_extent {25.0f};
    float shadow_bias {0.0005f};
    int   shadow_resolution {1024};

    /// Prepares matrices and shadow map for the next frame.
    void         update(const Transformation& transform);

    const Vec3f& direction() const {
        return direction_;
    }
    const Mat4f& view_projection() const {
        return view_projection_;
    }

    /// The shadow map or nullptr if the light casts no shadows.
    ShadowMap* shadow_map() const {
        return shadow_map_.get();
    }

    private:
    Vec3f                      direction_ {0.0f, -1.0f, 0.0f};
    Mat4f                      view_projection_ = Mat4f::eye();
    std::unique_ptr<ShadowMap> shadow_map_;
};
