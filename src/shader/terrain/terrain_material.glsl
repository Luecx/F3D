// Mirrors GpuTerrainMaterial in material/gpu_terrain_material.h

struct TextureLayer {
    uvec2 albedo; // the alpha channel is the height
    uvec2 normal;
};

struct TerrainMaterial {
    TextureLayer grass;
    TextureLayer litter;
    TextureLayer rock;
    TextureLayer pebbles;
    float        texture_size;
    float        water_level;
    float        shore_height;
    float        rock_slope;
    float        grass_amount;
    float        padding[3];
};

layout(std430, binding = 5) readonly buffer TerrainMaterialBuffer {
    TerrainMaterial terrain_materials[];
};
