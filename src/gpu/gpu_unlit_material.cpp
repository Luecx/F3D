#include "gpu_unlit_material.h"

#include "../material/unlit_material.h"

GpuUnlitMaterial::GpuUnlitMaterial(const UnlitMaterial& material)
    : color(material.color()) {}
