#include "gpu_directional_light.h"

#include "../lighting/directional_light.h"

GpuDirectionalLight::GpuDirectionalLight(const DirectionalLight& light)
    : color(light.color)
    , intensity(light.intensity)
    , direction(light.direction())
    , shadow_bias(light.shadow_bias)
    , view_projection(light.view_projection())
    , shadow_map(light.shadow_map() ? light.shadow_map()->handle() : 0)
    , shadow_texel_size(light.shadow_map() ? light.shadow_map()->texel_size() : 0.0f) {}
