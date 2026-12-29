#version 460 core

#include "../common/sky.glsl"

in vec2 v_position;

layout(location = 0) out vec4 out_color;

void main() {
    vec4 near = frame.inverse_view_projection * vec4(v_position, -1.0, 1.0);
    vec4 far  = frame.inverse_view_projection * vec4(v_position, 1.0, 1.0);
    out_color = vec4(sky_color(normalize(far.xyz / far.w - near.xyz / near.w), true, 5), 1.0);
}
