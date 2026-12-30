#version 460 core

#include "../common/bindless.glsl"
#include "../common/depth.glsl"
#include "../common/noise.glsl"
#include "particle.glsl"

#ifndef REFLECTION
layout(bindless_sampler) uniform sampler2D u_scene_depth;
#endif

in vec2 v_uv;
flat in vec4  v_color;
flat in vec3  v_ambient;
flat in vec3  v_sun;
flat in vec3  v_to_sun;
flat in vec2  v_noise_start;
flat in float v_relative_age;
flat in float v_fog;
flat in float v_distance;

layout(location = 0) out vec4 out_color; // alpha only hides, it does not weaken the color

// Fades out in front of surfaces, so that no edge shows where the flat particle cuts them. 0 behind them.
float visible_part() {
#ifdef REFLECTION
    return 1.0; // the depth test is enough for a small image
#else
    float depth = texelFetch(u_scene_depth, ivec2(gl_FragCoord.xy), 0).r;
    return clamp((distance_of_depth(depth, depth_projection()) - v_distance) / settings.softness, 0.0, 1.0);
#endif
}

// Density of a soft ball that may be torn
float ball_density(float ball) {
    if (settings.fraying <= 0.0) {
        return ball * ball;
    }
    // Holes that grow with the age tear the particle apart.
    float shape = fbm(v_noise_start + v_uv * 1.8 - vec2(0.0, 1.5 * v_relative_age), 3);
    return smoothstep(0.0, 0.5, ball - settings.fraying * shape * (0.6 + 0.9 * v_relative_age));
}

// Density in x and heat in y of a tongue of fire with its tip at the top
vec2 flame() {
    float height = v_uv.y * 0.5 + 0.5;
    float rise   = 2.2 * v_relative_age;
    // Waves run upwards and bend the tongue, the tip the most. Small ones fray its sides.
    float bend   = (noise(v_noise_start + vec2(0.0, 2.0 * height - rise)) - 0.5) * 1.9 * height;
    float fringe = (fbm(v_noise_start + vec2(3.0 * v_uv.x, 3.6 * height - 2.0 * rise), 3) - 0.5) * (0.7 + 1.5 * height);
    float width  = 0.62 * smoothstep(0.0, 0.3, height) * pow(1.0 - height, 0.75);
    float inside = 1.0 - abs(v_uv.x + bend) / max(width, 1e-3) + fringe;
    float ends   = smoothstep(0.0, 0.15, height) * smoothstep(1.0, 0.85, height);
    return vec2(smoothstep(0.0, 0.3, inside) * ends, clamp(inside * (1.15 - 0.8 * height), 0.0, 1.0));
}

void main() {
    float ball    = 1.0 - dot(v_uv, v_uv);
    float density = 0.0;
    vec3  glow    = v_color.rgb;
    if (settings.is_flame != 0u) {
        vec2 fire = flame();
        density   = fire.x;
        glow *= mix(vec3(0.6, 0.16, 0.04), vec3(1.0), smoothstep(0.1, 0.75, fire.y));
    } else if (ball > 0.0) {
        density = ball_density(ball);
    }
    float alpha = clamp(v_color.a * density * visible_part(), 0.0, 1.0);
    if (alpha < 0.002) {
        discard;
    }

    // Light and shadow side of a ball, but soft because light passes through smoke.
    vec3  normal  = vec3(v_uv, sqrt(max(ball, 0.0)));
    float sunny   = 0.6 + 0.4 * dot(normal, v_to_sun);
    vec3  color   = glow * (v_ambient + v_sun * sunny);
    float covered = alpha * settings.coverage;
    out_color     = vec4(mix(frame.environment.horizon_color * covered, color * alpha, v_fog), covered);
}
