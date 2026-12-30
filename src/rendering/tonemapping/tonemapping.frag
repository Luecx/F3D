#version 460 core

#include "../common/bindless.glsl"
#include "../common/frame.glsl"
#include "../common/scene_color.glsl"
#include "../common/tonemapping.glsl"

#ifndef VIEW
layout(bindless_sampler) uniform sampler2D u_bloom;
uniform bool u_has_bloom;
#endif

in vec2 v_uv;

layout(location = 0) out vec4 out_color;

void main() {
    vec3 color = scene_color(v_uv);

#ifdef VIEW
    // A view that sees itself would keep an invalid pixel forever and spread it.
    bool invalid = any(isnan(color)) || any(isinf(color));
    out_color    = vec4(invalid ? vec3(0.0) : color, 1.0);
#else
    if (u_has_bloom) {
        color += frame.environment.bloom * texture(u_bloom, v_uv).rgb;
    }
    const float GAMMA = 2.2;
    out_color         = vec4(pow(tonemap(color * frame.environment.exposure), vec3(1.0 / GAMMA)), 1.0);
#endif
}
