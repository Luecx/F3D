#version 460 core

#include "../common/box.glsl"
#include "../common/frame.glsl"
#include "fire.glsl"

out vec3 v_world_position;
out float v_distance;
flat out int v_fire;

void main() {
    v_fire = gl_InstanceID / 6;
    vec3 low;
    vec3 high;
    fire_box(fires[v_fire], low, high);
    v_world_position = fires[v_fire].position + mix(low, high, box_corner(gl_InstanceID % 6, gl_VertexID));
    gl_Position      = frame.view_projection * vec4(v_world_position, 1.0);
    v_distance       = gl_Position.w;
}
