#version 460 core

#include "../common/bindless.glsl"

layout(bindless_sampler) uniform sampler2D u_light_shafts;

in vec2 v_uv;

layout(location = 0) out vec4 out_color;

// Enlarges the small image and blurs away the pattern of its samples
void main() {
    vec2 pixel = 1.0 / vec2(textureSize(u_light_shafts, 0));
    vec3 sum   = vec3(0.0);
    for (int x = 0; x < 3; ++x) {
        for (int y = 0; y < 3; ++y) {
            sum += texture(u_light_shafts, v_uv + (vec2(x, y) - 1.0) * 1.5 * pixel).rgb;
        }
    }
    out_color = vec4(sum / 9.0, 1.0);
}
