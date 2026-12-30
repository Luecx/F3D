// Mirrors GpuOceanMaterial in gpu/gpu_ocean_material.h and GpuGerstnerWave in gpu/gpu_gerstner_wave.h

struct GerstnerWave {
    vec2  wave_vector;
    float amplitude;
    float push;
    float frequency;
    float phase;
    float length;
    float padding;
};

struct OceanMaterial {
    vec3         absorption;
    float        wave_height;
    vec3         scatter_color;
    float        ripple_strength;
    vec2         wind_direction;
    float        foam;
    float        padding;
    GerstnerWave waves[OCEAN_WAVE_COUNT];
};

layout(std430, binding = 9) readonly buffer OceanMaterialBuffer {
    OceanMaterial ocean_materials[];
};
