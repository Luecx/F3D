#version 460 core

#include "../common/bindless.glsl"
#include "../common/frame.glsl"
#include "../common/material_components.glsl"
#include "../common/tonemapping.glsl"

// Mirrors GpuUnlitMaterial in material/gpu_unlit_material.h
struct UnlitMaterial {
    ColorComponent color;
};

layout(std430, binding = 2) readonly buffer UnlitMaterialBuffer {
    UnlitMaterial unlit_materials[];
};

in vec2 v_uv;
flat in uint v_material;

layout(location = 0) out vec4 out_color;

void main() {
    out_color = vec4(inverse_tonemap(evaluate(unlit_materials[v_material].color, v_uv)) / frame.environment.exposure, 1.0);
}
