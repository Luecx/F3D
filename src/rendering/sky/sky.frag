#version 460 core

#include "../common/sky.glsl"

in vec2 v_position;

layout(location = 0) out vec4 out_color;

void main() {
    vec4 near = frame.inverse_view_projection * vec4(v_position, -1.0, 1.0);
    vec4 far  = frame.inverse_view_projection * vec4(v_position, 1.0, 1.0);
    vec3 direction = normalize(far.xyz / far.w - near.xyz / near.w);
#ifdef REFLECTION
    vec3 color = sky_color(direction, false, 5);
    out_color  = vec4(mix(frame.environment.ambient_ground, color, smoothstep(-0.1, 0.0, direction.y)), 1.0);
#else
    out_color = vec4(sky_color(direction, true, 5), 1.0);
#endif
}
