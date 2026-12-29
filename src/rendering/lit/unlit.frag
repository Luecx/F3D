#version 460 core

#include "../common/bindless.glsl"
#include "../common/frame.glsl"
#include "../common/material_components.glsl"
#include "../common/tonemapping.glsl"

// Mirrors GpuUnlitMaterial in gpu/gpu_unlit_material.h
struct UnlitMaterial {
    ColorComponent color;
};

layout(std430, binding = 2) readonly buffer UnlitMaterialBuffer {
    UnlitMaterial unlit_materials[];
};

// The image of a view. It has linear colors like the image it is drawn into.
layout(bindless_sampler) uniform sampler2D u_view;
uniform bool u_has_view;

in vec2 v_uv;
flat in uint v_material;

layout(location = 0) out vec4 out_color;

void main() {
    if (u_has_view) {
        out_color = vec4(texture(u_view, v_uv).rgb, 1.0);
        return;
    }
    out_color = vec4(inverse_tonemap(evaluate(unlit_materials[v_material].color, v_uv)) / frame.environment.exposure, 1.0);
}
