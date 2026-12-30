#include "gpu_hologram_material.h"

#include "../material/hologram_material.h"

GpuHologramMaterial::GpuHologramMaterial(const HologramMaterial& material)
    : color {material.color()[0], material.color()[1], material.color()[2]}
    , intensity(material.intensity())
    , coverage(material.coverage())
    , line_distance(material.line_distance())
    , flicker(material.flicker())
    , glitch(material.glitch()) {}
