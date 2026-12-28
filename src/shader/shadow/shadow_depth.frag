#version 460 core

// With CUT_OUT the holes in the textures of foliage let light through.
#ifdef CUT_OUT
#include "../common/bindless.glsl"
#include "../common/material_components.glsl"
#include "../foliage/foliage_material.glsl"

in vec2 v_uv;
flat in uint v_material;
#endif

uniform bool  u_is_point_light;
uniform vec3  u_light_position;
uniform float u_light_radius;

in vec3 v_world_position;

void main() {
#ifdef CUT_OUT
    if (leaf_color(foliage_materials[v_material], v_uv).a < ALPHA_CUTOFF) {
        discard;
    }
#endif
    float distance = length(v_world_position - u_light_position) / u_light_radius;
    gl_FragDepth   = u_is_point_light ? clamp(distance, 0.0, 1.0) : gl_FragCoord.z;
}
