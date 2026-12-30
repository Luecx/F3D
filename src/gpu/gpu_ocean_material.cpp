#include "gpu_ocean_material.h"

#include <algorithm>

GpuOceanMaterial::GpuOceanMaterial(const OceanMaterial& material)
    : absorption {material.absorption()[0], material.absorption()[1], material.absorption()[2]}
    , wave_height(material.wave_height())
    , scatter_color {material.scatter_color()[0], material.scatter_color()[1], material.scatter_color()[2]}
    , ripple_strength(material.ripple_strength())
    , wind_direction {material.wind_direction()[0], material.wind_direction()[1]}
    , foam(material.foam()) {
    const auto source = material.waves();
    std::transform(source.begin(), source.end(), waves, [](const GerstnerWave& wave) { return GpuGerstnerWave(wave); });
}
