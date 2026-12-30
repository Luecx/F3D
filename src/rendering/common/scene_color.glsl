// The finished scene in linear HDR colors: the main image with the transparent parts in front of it. Needs bindless.glsl.

layout(bindless_sampler) uniform sampler2D u_opaque;
layout(bindless_sampler) uniform sampler2D u_accumulation;
layout(bindless_sampler) uniform sampler2D u_revealage;

vec3 scene_color(vec2 uv) {
    vec3  opaque       = texture(u_opaque, uv).rgb;
    vec4  accumulation = texture(u_accumulation, uv);
    float revealage    = texture(u_revealage, uv).r; // how much of the background is still visible
    return mix(accumulation.rgb / max(accumulation.a, 1e-4), opaque, revealage);
}
