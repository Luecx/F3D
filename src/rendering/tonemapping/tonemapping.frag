#version 460 core

#include "../common/bindless.glsl"
#include "../common/frame.glsl"
#include "../common/tonemapping.glsl"

layout(bindless_sampler) uniform sampler2D u_opaque;
layout(bindless_sampler) uniform sampler2D u_accumulation;
layout(bindless_sampler) uniform sampler2D u_revealage;

in vec2 v_uv;

layout(location = 0) out vec4 out_color;

void main() {
    vec3  opaque       = texture(u_opaque, v_uv).rgb;
    vec4  accumulation = texture(u_accumulation, v_uv);
    float revealage    = texture(u_revealage, v_uv).r; // how much of the background is still visible

    vec3 transparent = accumulation.rgb / max(accumulation.a, 1e-4);
    vec3 color       = mix(transparent, opaque, revealage);

#ifdef VIEW
    // A view that sees itself would keep an invalid pixel forever and spread it.
    bool invalid = any(isnan(color)) || any(isinf(color));
    out_color    = vec4(invalid ? vec3(0.0) : color, 1.0);
#else
    const float GAMMA = 2.2;
    out_color         = vec4(pow(tonemap(color * frame.environment.exposure), vec3(1.0 / GAMMA)), 1.0);
#endif
}
