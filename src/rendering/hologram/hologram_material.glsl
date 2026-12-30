// Mirrors GpuHologramMaterial in gpu/gpu_hologram_material.h

struct HologramMaterial {
    vec3  color;
    float intensity;
    float coverage;
    float line_distance;
    float flicker;
    float glitch;
};

layout(std430, binding = 15) readonly buffer HologramMaterialBuffer {
    HologramMaterial hologram_materials[];
};
