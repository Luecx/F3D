#version 460 core

#include "ocean_detail.glsl"
#include "ocean_waves.glsl"

// Fractional: new vertices grow out of existing ones instead of appearing suddenly.
layout(triangles, fractional_even_spacing, ccw) in;

in vec3 tc_calm_position[];
patch in uint tc_material;

out vec3 v_world_position;
out vec2 v_calm_position;
flat out uint v_material;

void main() {
    precise vec3 calm = gl_TessCoord.x * tc_calm_position[0] + gl_TessCoord.y * tc_calm_position[1] + gl_TessCoord.z * tc_calm_position[2];
    float        far  = distance(frame.camera_position, calm);
    vec3         moved = calm + ocean_wave(tc_material, calm.xz, edge_length(far)).displacement;

    v_world_position = moved;
    v_calm_position  = calm.xz;
    v_material       = tc_material;
    gl_Position      = frame.view_projection * vec4(moved, 1.0);
}
