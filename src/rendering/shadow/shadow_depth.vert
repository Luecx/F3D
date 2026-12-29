#version 460 core

#include "../common/instance.glsl"

layout(location = 0) in vec3 in_position;
#ifdef CUT_OUT
layout(location = 2) in vec2 in_uv;
layout(location = 3) in uint in_material_slot;

layout(std430, binding = 4) readonly buffer MaterialTable {
    uint material_table[];
};

out vec2 v_uv;
flat out uint v_material;
#endif

uniform mat4 u_view_projection;

out vec3 v_world_position;

void main() {
    vec4 world_position = instances[gl_InstanceID].transform * vec4(in_position, 1.0);
    v_world_position    = world_position.xyz;
#ifdef CUT_OUT
    v_uv       = in_uv;
    v_material = material_table[in_material_slot];
#endif
    gl_Position         = u_view_projection * world_position;
}
