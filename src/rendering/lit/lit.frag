#version 460 core

#include "../common/bindless.glsl"
#include "../common/lit_common.glsl"

layout(location = 0) out vec4 out_color;

void main() {
    Surface surface = evaluate_surface();
    surface.occlusion *= ambient_occlusion();
    out_color = vec4(apply_fog(evaluate_lit_color(surface), v_world_position), 1.0);
}
