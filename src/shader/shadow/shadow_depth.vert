#version 460 core

#include "../common/instance.glsl"

layout(location = 0) in vec3 in_position;

uniform mat4 u_view_projection;

out vec3 v_world_position;

void main() {
    vec4 world_position = instances[gl_InstanceID].transform * vec4(in_position, 1.0);
    v_world_position    = world_position.xyz;
    gl_Position         = u_view_projection * world_position;
}
