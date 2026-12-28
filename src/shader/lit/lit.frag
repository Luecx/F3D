#version 460 core

#include "../common/bindless.glsl"
#include "lit_common.glsl"

layout(location = 0) out vec4 out_color;

void main() {
    out_color = vec4(evaluate_lit_color(evaluate_surface()), 1.0);
}
