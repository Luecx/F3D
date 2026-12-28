#include "spot_light.h"

#include "light_view.h"

#include <algorithm>

void SpotLight::update(const Transformation& transform) {
    constexpr float NEAR_PLANE        = 0.1f;
    constexpr float MAX_FIELD_OF_VIEW = 175.0f;    // a projection cannot reach 180 degrees

    position_                         = transform.global_position();
    direction_                        = -transform.global_zaxis().normalised();

    const float field_of_view         = std::min(2.0f * std::max(inner_angle_deg, outer_angle_deg), MAX_FIELD_OF_VIEW);
    const Mat4f projection            = Mat4f().view_perspective(field_of_view, 1.0f, NEAR_PLANE, range);
    view_projection_                  = projection.matmul(light_view(position_, direction_));
    ShadowMap::update(shadow_map_, casts_shadows, TextureType::TEX_2D, shadow_resolution);
}
