#version 460 core

#include "../common/box.glsl"
#include "../common/frame.glsl"
#include "jet_flame.glsl"

out vec3 v_world_position;
out float v_distance;
flat out int v_jet;

void main() {
    v_jet       = gl_InstanceID / 6;
    vec3 corner = box_corner(gl_InstanceID % 6, gl_VertexID);

    JetFlame jet     = jet_flames[v_jet];
    vec3     local   = vec3((corner.xy * 2.0 - 1.0) * BOX_WIDTH * jet.radius, corner.z * jet.length);
    v_world_position = jet.position + jet_axes(jet) * local;
    gl_Position      = frame.view_projection * vec4(v_world_position, 1.0);
    v_distance       = gl_Position.w;
}
