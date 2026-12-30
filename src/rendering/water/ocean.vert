#version 460 core

#include "../common/frame.glsl"
#include "../common/instance.glsl"

layout(location = 0) in vec3 in_position;
layout(location = 3) in uint in_material_slot;

layout(std430, binding = 4) readonly buffer MaterialTable {
    uint material_table[];
};

// The calm water. The waves follow after the triangles have been divided.
out vec3 v_calm_position;
flat out uint v_material;

void main() {
    v_calm_position = (instances[gl_InstanceID].transform * vec4(in_position, 1.0)).xyz;
    v_material      = material_table[in_material_slot];
}
