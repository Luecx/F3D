#include "point_light.h"

#include "../math/cube_map_views.h"

void PointLight::update(const Transformation& transform) {
    constexpr float NEAR_PLANE = 0.1f;

    position_                  = transform.global_position();
    ShadowMap::update(shadow_map_, casts_shadows, TextureType::TEX_CUBE_MAP, shadow_resolution);
    if (casts_shadows) {
        view_projections_ = cube_map_views(position_, NEAR_PLANE, radius);
    }
}
