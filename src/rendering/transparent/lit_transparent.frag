#version 460 core

#include "../common/bindless.glsl"
#include "../common/lit_common.glsl"

layout(location = 0) out vec4 out_accumulation;
layout(location = 1) out float out_revealage;

void main() {
    Surface surface = evaluate_surface();
    float   alpha   = 1.0 - surface.transmission;
    if (alpha <= 0.0001) {
        discard;
    }

    // The weight has to be in color and alpha, the composite pass divides one by the other.
    float weight     = max(alpha, 0.01) * 8.0 + 0.01;
    out_accumulation = vec4(apply_fog(evaluate_pbr_color(surface), v_world_position) * alpha, alpha) * weight;
    out_revealage    = alpha;
}
