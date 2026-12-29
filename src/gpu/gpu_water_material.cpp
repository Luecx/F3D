#include "gpu_water_material.h"

#include "../material/water_material.h"

GpuWaterMaterial::GpuWaterMaterial(const WaterMaterial& material)
    : absorption {material.absorption()[0], material.absorption()[1], material.absorption()[2]}
    , wave_strength(material.wave_strength())
    , scatter_color {material.scatter_color()[0], material.scatter_color()[1], material.scatter_color()[2]}
    , wave_length(material.wave_length())
    , flow_speed(material.flow_speed())
    , foam(material.foam()) {}
