#include "gpu_terrain_material.h"

#include "../material/terrain_material.h"

GpuTerrainMaterial::GpuTerrainMaterial(const TerrainMaterial& material)
    : grass(material.grass())
    , litter(material.litter())
    , rock(material.rock())
    , pebbles(material.pebbles())
    , texture_size(material.texture_size())
    , water_level(material.water_level())
    , shore_height(material.shore_height())
    , rock_slope(material.rock_slope())
    , grass_amount(material.grass_amount()) {}
