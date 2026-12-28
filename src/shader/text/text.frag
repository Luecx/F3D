#version 460 core

#extension GL_ARB_bindless_texture : require

// Distance to the outline of the character: 0.5 on it, more inside, less outside
layout(bindless_sampler) uniform sampler2D u_font;

in vec2 v_uv;
flat in vec4 v_color;
flat in uint v_filled;

layout(location = 0) out vec4 out_color;

void main() {
    if (v_filled != 0u) {
        out_color = v_color;
        return;
    }
    float value  = texture(u_font, v_uv).r - 0.5;
    float pixels = 2.0 * FONT_SPREAD * value / max(length(dFdy(v_uv * vec2(textureSize(u_font, 0)))), 1e-6);
    float inside = clamp(pixels + 0.5, 0.0, 1.0);
    // A dark edge keeps text readable on any background.
    float edge = 0.6 * smoothstep(-0.45, -0.05, value);
    float alpha = mix(edge, 1.0, inside);
    out_color   = vec4(v_color.rgb * inside / max(alpha, 1e-4), alpha * v_color.a);
}
