#version 460 core

// Dual filter blur: a few samples between the pixels are enough, because every step changes the resolution.

#include "../common/bindless.glsl"

layout(bindless_sampler) uniform sampler2D u_image;
uniform bool u_enlarge;

in vec2 v_uv;

layout(location = 0) out vec3 out_color;

vec3 at(vec2 offset) {
    return textureLod(u_image, v_uv + offset, 0.0).rgb;
}

void main() {
    vec2 pixel = 1.0 / vec2(textureSize(u_image, 0));
    if (u_enlarge) {
        vec3 sides   = at(vec2(-pixel.x, 0.0)) + at(vec2(pixel.x, 0.0)) + at(vec2(0.0, -pixel.y)) + at(vec2(0.0, pixel.y));
        vec3 corners = at(-0.5 * pixel) + at(0.5 * pixel) + at(vec2(0.5, -0.5) * pixel) + at(vec2(-0.5, 0.5) * pixel);
        out_color    = (sides + 2.0 * corners) / 12.0;
    } else {
        vec3 corners = at(-pixel) + at(pixel) + at(vec2(pixel.x, -pixel.y)) + at(vec2(-pixel.x, pixel.y));
        out_color    = (4.0 * at(vec2(0.0)) + corners) / 8.0;
    }
}
