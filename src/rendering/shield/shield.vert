#version 460 core

#include "../common/frame.glsl"
#include "../common/instance.glsl"
#include "shield_material.glsl"

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 3) in uint in_material_slot;

// Belongs to the model: which material each slot uses
layout(std430, binding = 4) readonly buffer MaterialTable {
    uint material_table[];
};

// The space of the model is in meters here, but without the rotation and position of the object.
out vec3 v_world_position;
out vec3 v_model_position;
out vec3 v_normal;
out vec3 v_model_normal;
flat out uint v_material;

void main() {
    v_material        = material_table[in_material_slot];
    float offset      = shield_materials[v_material].offset;
    mat4  model       = instances[gl_InstanceID].transform;
    vec3  scale       = vec3(length(model[0].xyz), length(model[1].xyz), length(model[2].xyz));
    v_model_normal    = normalize(in_normal / scale);
    v_model_position  = in_position * scale + offset * v_model_normal;
    v_normal          = normalize(mat3(model) * (v_model_normal / scale));
    v_world_position  = (model * vec4(in_position, 1.0)).xyz + offset * v_normal;
    gl_Position       = frame.view_projection * vec4(v_world_position, 1.0);
}
