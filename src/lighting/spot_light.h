#pragma once

#include "../ecs/ecs.h"
#include "../math/mat.h"
#include "../math/transformation.h"
#include "shadow_map.h"

#include <memory>

/** @brief Light with a cone. Shines along the negative z axis of its Transformation. */
class SpotLight : public ecs::ComponentOf<SpotLight> {
    public:
    Vec3f color {1.0f, 1.0f, 1.0f};
    float intensity {2.0f};
    float range {25.0f};
    float inner_angle_deg {20.0f};    ///< Full brightness up to this angle from the axis.
    float outer_angle_deg {30.0f};    ///< No light beyond this angle from the axis.
    bool  enabled {true};

    bool  casts_shadows {true};
    float shadow_bias {0.001f};
    int   shadow_resolution {1024};

    /// Prepares matrices and shadow map for the next frame.
    void         update(const Transformation& transform);

    const Vec3f& position() const {
        return position_;
    }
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
    Vec3f                      position_ {0.0f, 0.0f, 0.0f};
    Vec3f                      direction_ {0.0f, -1.0f, 0.0f};
    Mat4f                      view_projection_ = Mat4f::eye();
    std::unique_ptr<ShadowMap> shadow_map_;
};
