#pragma once

#include "../ecs/ecs.h"
#include "../math/mat.h"
#include "../math/transformation.h"
#include "shadow_map.h"

#include <array>
#include <memory>

/** @brief Light that shines in all directions. */
class PointLight : public ecs::ComponentOf<PointLight> {
    public:
    static constexpr int FACE_COUNT = 6;

    Vec3f                color {1.0f, 1.0f, 1.0f};
    float                intensity {1.0f};
    float                radius {10.0f};    ///< No light beyond this distance.
    bool                 enabled {true};

    bool                 casts_shadows {false};    ///< Costs six shadow passes.
    float                shadow_bias {0.05f};      ///< In world units.
    int                  shadow_resolution {1024};

    /// Prepares matrices and shadow map for the next frame.
    void         update(const Transformation& transform);

    const Vec3f& position() const {
        return position_;
    }

    /// The view of one face of the shadow cube map.
    const Mat4f& view_projection(int face) const {
        return view_projections_[static_cast<std::size_t>(face)];
    }

    /// The shadow map or nullptr if the light casts no shadows.
    ShadowMap* shadow_map() const {
        return shadow_map_.get();
    }

    private:
    Vec3f                         position_ {0.0f, 0.0f, 0.0f};
    std::array<Mat4f, FACE_COUNT> view_projections_;
    std::unique_ptr<ShadowMap>    shadow_map_;
};
