// Mirrors GpuPbrMaterial in material/gpu_pbr_material.h. Needs material_components.glsl.

struct PbrMaterial {
    ColorComponent base_color;
    ColorComponent emission;
    FloatComponent metallic;
    FloatComponent roughness;
    FloatComponent transmission;
    uvec2          normal_map;
    uvec2          padding;
};

layout(std430, binding = 3) readonly buffer PbrMaterialBuffer {
    PbrMaterial pbr_materials[];
};

// The material at one point of the surface
struct Surface {
    vec3  position;
    vec3  normal;
    vec3  view; // towards the camera
    vec3  base_color;
    vec3  emission;
    float metallic;
    float roughness;
    float transmission;
};
