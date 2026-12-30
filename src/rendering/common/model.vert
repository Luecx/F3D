#version 460 core

#include "frame.glsl"
#include "instance.glsl"

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in uint in_material_slot;
layout(location = 4) in float in_occlusion;

// Belongs to the model: which material each slot uses
layout(std430, binding = 4) readonly buffer MaterialTable {
    uint material_table[];
};

out vec3 v_world_position;
out vec3 v_model_position; // in meters, but without the rotation and position of the object
out vec3 v_normal;
out vec2 v_uv;
out float v_occlusion;
flat out uint v_material;
flat out vec4 v_custom;

// The depth pass and the materials have to compute exactly the same depth.
invariant gl_Position;

void main() {
    mat4 model          = instances[gl_InstanceID].transform;
    vec4 world_position = model * vec4(in_position, 1.0);

    v_world_position = world_position.xyz;
    v_model_position = in_position * vec3(length(model[0].xyz), length(model[1].xyz), length(model[2].xyz));
    v_normal         = transpose(inverse(mat3(model))) * in_normal;
    v_uv             = in_uv;
    v_occlusion      = in_occlusion;
    v_custom         = instances[gl_InstanceID].custom;
    v_material       = material_table[in_material_slot];
    gl_Position      = frame.view_projection * world_position;
}
