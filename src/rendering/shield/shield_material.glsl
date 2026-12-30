// Mirrors GpuShieldMaterial in gpu/gpu_shield_material.h

struct ShieldMaterial {
    vec3  color;
    float intensity;
    float pattern;
    float line_width;
    float distortion;
    float wave_speed;
    float cell_size;
    float offset;
    vec2  padding;
};

layout(std430, binding = 14) readonly buffer ShieldMaterialBuffer {
    ShieldMaterial shield_materials[];
};
