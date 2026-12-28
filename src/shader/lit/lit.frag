#version 460 core

#include "../common/bindless.glsl"
#include "lit_common.glsl"

layout(location = 0) out vec4 out_color;

void main() {
    out_color = vec4(apply_fog(evaluate_lit_color(evaluate_surface()), v_world_position), 1.0);
}
