#version 460 core

// Depth and normal of the surface. With CUT_OUT the holes in the textures of foliage stay open.
#ifdef CUT_OUT
#include "../common/bindless.glsl"
#include "../common/material_components.glsl"
#include "../foliage/foliage_material.glsl"

in vec2 v_uv;
flat in uint v_material;
#endif

in vec3 v_normal;

layout(location = 0) out vec4 out_normal;

void main() {
#ifdef CUT_OUT
    if (leaf_color(foliage_materials[v_material], v_uv).a < ALPHA_CUTOFF) {
        discard;
    }
    out_normal = vec4(normalize(v_normal), 0.0);
#else
    out_normal = vec4(normalize(gl_FrontFacing ? v_normal : -v_normal), 0.0);
#endif
}
