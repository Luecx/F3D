#include "gpu_foliage_material.h"

#include "../material/foliage_material.h"

GpuFoliageMaterial::GpuFoliageMaterial(const FoliageMaterial& material)
    : color(material.color())
    , translucency {material.translucency()[0], material.translucency()[1], material.translucency()[2]}
    , roughness(material.roughness()) {}
