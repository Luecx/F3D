#version 460 core

#include "../common/box.glsl"
#include "../common/frame.glsl"
#include "fire.glsl"

out vec3 v_world_position;
out float v_distance;
flat out int v_fire;

void main() {
    v_fire = gl_InstanceID / 6;
    Fire fire = fires[v_fire];
    int  side = gl_InstanceID % 6;
    if (is_small(fire)) {
        // The first sheet, the other sides stay empty
        vec3 right;
        vec3 forward;
        vec3 up;
        sheet_axes(fire, fire.position - frame.camera_position, right, forward, up);
        float lean   = dot(fire.lean, right);
        float reach  = 1.35 * fire.radius;
        float across = mix(min(lean, 0.0) - reach, max(lean, 0.0) + reach, float(gl_VertexID & 1));
        float depth  = (0.5 / float(SMALL_SHEETS) * 2.0 - 1.0) * fire.radius;
        v_world_position = fire.position + vec3(right.z, 0.0, -right.x) * depth;
        if (side == 0) {
            v_world_position += right * across + up * (fire.height * float(gl_VertexID >> 1));
        }
    } else {
        vec3 low;
        vec3 high;
        fire_box(fire, low, high);
        v_world_position = fire.position + mix(low, high, box_corner(side, gl_VertexID));
    }
    gl_Position      = frame.view_projection * vec4(v_world_position, 1.0);
    v_distance       = gl_Position.w;
}
