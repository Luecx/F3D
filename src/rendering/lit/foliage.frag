#version 460 core

#include "../common/bindless.glsl"
#include "../common/material_components.glsl"
#include "../common/lighting.glsl"
#include "../common/foliage_material.glsl"

in vec3 v_world_position;
in vec3 v_normal;
in vec2 v_uv;
in float v_occlusion;
flat in uint v_material;
flat in vec4 v_custom;

layout(location = 0) out vec4 out_color;

void main() {
    FoliageMaterial material = foliage_materials[v_material];
    vec4            color    = leaf_color(material, v_uv);
    // The edges mostly lie outside of the leaves.
    if (color.a < ALPHA_CUTOFF && frame.wireframe == 0u) {
        discard;
    }

    Surface surface;
    surface.position     = v_world_position;
    surface.normal       = normalize(v_normal);
    surface.view         = normalize(frame.camera_position - v_world_position);
    surface.base_color   = color.rgb * (1.0 + v_custom.rgb);
    surface.emission     = vec3(0.0);
    surface.metallic     = 0.0;
    surface.roughness    = material.roughness;
    surface.transmission = 0.0;
    surface.occlusion    = v_occlusion * ambient_occlusion();
    surface.translucency = material.translucency * v_occlusion;
    out_color            = vec4(apply_fog(evaluate_lit_color(surface), v_world_position), 1.0);
}
