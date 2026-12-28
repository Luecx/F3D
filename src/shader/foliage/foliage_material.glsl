// Mirrors GpuFoliageMaterial in material/gpu_foliage_material.h. Needs material_components.glsl.

struct FoliageMaterial {
    ColorComponent color;
    vec3           translucency;
    float          roughness;
};

layout(std430, binding = 6) readonly buffer FoliageMaterialBuffer {
    FoliageMaterial foliage_materials[];
};

// Color and shape of a leaf. Pixels below ALPHA_CUTOFF do not belong to it.
const float ALPHA_CUTOFF = 0.45;

vec4 leaf_color(FoliageMaterial material, vec2 uv) {
    if (!has_texture(material.color.texture_handle)) {
        return vec4(material.color.color, 1.0);
    }
    vec4 color = sample_texture(material.color.texture_handle, uv);
    // Small mipmaps mix leaves and holes. Without a correction distant trees would lose their leaves.
    const float TEXTURE_SIZE = 1024.0;
    vec2        dx           = dFdx(uv) * TEXTURE_SIZE;
    vec2        dy           = dFdy(uv) * TEXTURE_SIZE;
    float       level        = max(0.5 * log2(max(dot(dx, dx), dot(dy, dy))), 0.0);
    color.a *= 1.0 + 0.07 * level;
    return color;
}
