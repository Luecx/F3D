// Mirrors material/gpu_color_component.h and material/gpu_float_component.h.
// Needs bindless.glsl. A handle of 0 means that the constant is used.

struct ColorComponent {
    vec3  color;
    uvec2 texture_handle;
    uvec2 padding;
};

struct FloatComponent {
    uvec2 texture_handle;
    float value;
    uint  inverted;
};

vec3 evaluate(ColorComponent component, vec2 uv) {
    return has_texture(component.texture_handle) ? sample_texture(component.texture_handle, uv).rgb : component.color;
}

float evaluate(FloatComponent component, vec2 uv) {
    float value = has_texture(component.texture_handle) ? sample_texture(component.texture_handle, uv).r : component.value;
    return component.inverted != 0u ? 1.0 - value : value;
}
