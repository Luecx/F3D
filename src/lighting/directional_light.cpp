#include "directional_light.h"

#include "light_view.h"

void DirectionalLight::update(const Transformation& transform) {
    constexpr float NEAR_PLANE = 0.1f;

    direction_                 = -transform.global_zaxis().normalised();
    const Mat4f projection     = Mat4f().view_orthogonal(-shadow_extent, shadow_extent, -shadow_extent, shadow_extent, NEAR_PLANE, shadow_distance);
    view_projection_           = projection.matmul(light_view(transform.global_position(), direction_));
    ShadowMap::update(shadow_map_, casts_shadows, TextureType::TEX_2D, shadow_resolution);
}
