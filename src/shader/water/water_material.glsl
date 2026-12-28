// Mirrors GpuWaterMaterial in material/gpu_water_material.h

struct WaterMaterial {
    vec3  absorption;
    float wave_strength;
    vec3  scatter_color;
    float wave_length;
    float flow_speed;
    float foam;
    vec2  padding;
};

layout(std430, binding = 7) readonly buffer WaterMaterialBuffer {
    WaterMaterial water_materials[];
};
