#include "gpu_pbr_material.h"

#include "../material/pbr_material.h"

GpuPbrMaterial::GpuPbrMaterial(const PbrMaterial& material)
    : base_color(material.base_color())
    , emission(material.emission())
    , metallic(material.metallic())
    , roughness(material.roughness())
    , transmission(material.transmission())
    , normal_map(material.normal_map() ? material.normal_map()->gpu_handle() : 0) {}
