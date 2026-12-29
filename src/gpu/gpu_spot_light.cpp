#include "gpu_spot_light.h"

#include "../lighting/spot_light.h"

#include <cmath>

namespace {

float cos_degrees(float degrees) {
    return std::cos(degrees * 3.14159265358979323846f / 180.0f);
}

}    // namespace

GpuSpotLight::GpuSpotLight(const SpotLight& light)
    : color(light.color)
    , intensity(light.intensity)
    , position(light.position())
    , range(light.range)
    , direction(light.direction())
    , cos_inner(cos_degrees(light.inner_angle_deg))
    , cos_outer(cos_degrees(light.outer_angle_deg))
    , shadow_bias(light.shadow_bias)
    , shadow_map(light.shadow_map() ? light.shadow_map()->handle() : 0)
    , view_projection(light.view_projection())
    , shadow_texel_size(light.shadow_map() ? light.shadow_map()->texel_size() : 0.0f) {}
