#include "gpu_point_light.h"

#include "../lighting/point_light.h"

GpuPointLight::GpuPointLight(const PointLight& light)
    : color(light.color)
    , intensity(light.intensity)
    , position(light.position())
    , radius(light.radius)
    , shadow_map(light.shadow_map() ? light.shadow_map()->handle() : 0)
    , shadow_bias(light.shadow_bias) {}
