#version 460 core

#include "../common/instance.glsl"
#include "hologram_glitch.glsl"

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 3) in uint in_material_slot;

// Belongs to the model: which material each slot uses
layout(std430, binding = 4) readonly buffer MaterialTable {
    uint material_table[];
};

uniform vec2 u_model_height; // its lowest and highest point
uniform int  u_slip;         // see hologram_glitch.glsl

out vec3 v_world_position;
out vec3 v_normal;
out float v_height;      // above the lowest point, in meters
flat out float v_total;  // height of the whole model in meters
flat out float v_built;  // how much of it is there
flat out float v_seed;
flat out uint v_material;

// The first pass only draws the depth and the second one has to hit it exactly.
invariant gl_Position;

void main() {
    Instance instance       = instances[gl_InstanceID];
    float    scale          = length(vec3(instance.transform[1]));
    vec4     world_position = instance.transform * vec4(in_position, 1.0);

    v_seed     = 0.37 * float(gl_InstanceID);
    v_height   = (in_position.y - u_model_height.x) * scale;
    v_total    = (u_model_height.y - u_model_height.x) * scale;
    v_built    = v_total * (1.0 - instance.custom.x);
    v_normal   = transpose(inverse(mat3(instance.transform))) * in_normal;
    v_material = material_table[in_material_slot];

    if (u_slip != 0) {
        vec3 to_camera = frame.camera_position - instance.transform[3].xyz;
        world_position.xyz += normalize(vec3(to_camera.z, 0.0, -to_camera.x) + vec3(1e-5, 0.0, 0.0)) * (slip_width() * float(u_slip));
    }
    v_world_position = world_position.xyz;
    gl_Position      = frame.view_projection * world_position;
    if (u_slip != 0 && !is_disturbed(v_seed)) {
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0); // outside of the image, so this pass costs nothing
    }
}
