#version 460 core

uniform bool  u_is_point_light;
uniform vec3  u_light_position;
uniform float u_light_radius;

in vec3 v_world_position;

void main() {
    float distance = length(v_world_position - u_light_position) / u_light_radius;
    gl_FragDepth   = u_is_point_light ? clamp(distance, 0.0, 1.0) : gl_FragCoord.z;
}
