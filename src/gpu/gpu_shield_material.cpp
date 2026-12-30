#include "gpu_shield_material.h"

#include "../material/shield_material.h"

GpuShieldMaterial::GpuShieldMaterial(const ShieldMaterial& material)
    : color {material.color()[0], material.color()[1], material.color()[2]}
    , intensity(material.intensity())
    , pattern(material.pattern())
    , line_width(material.line_width())
    , distortion(material.distortion())
    , wave_speed(material.wave_speed())
    , cell_size(material.cell_size())
    , offset(material.offset()) {}
