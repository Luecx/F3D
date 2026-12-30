#version 460 core

#include "../common/bindless.glsl"
#include "../common/box.glsl"
#include "../common/depth.glsl"
#include "../common/fog.glsl"
#include "../common/noise.glsl"
#include "fire.glsl"

#ifndef REFLECTION
layout(bindless_sampler) uniform sampler2D u_scene_depth;
#endif

in vec3 v_world_position;
in float v_distance;
flat in int v_fire;

layout(location = 0) out vec4 out_color; // alpha only hides, it does not weaken the color

#ifdef REFLECTION
const int STEPS = 16;
#else
const int STEPS = 40;
#endif

// How far the ray can go until it hits something, relative to the way to this pixel of the box.
float free_way() {
#ifdef REFLECTION
    return 1e6; // the depth test is enough for a small image
#else
    float depth = texelFetch(u_scene_depth, ivec2(gl_FragCoord.xy), 0).r;
    return distance_of_depth(depth, depth_projection()) / v_distance;
#endif
}

const float HIGHEST_REACH = 1.1;  // of a single flame, relative to the height of the fire
const float LOWEST_BODY   = -0.9; // further outside not even the noise makes flames

// Radius of the flames at a relative height: widest a little above the ground, pointed at the top.
float fire_width(float height) {
    return (0.8 + 0.6 * height) * (1.0 - height * height);
}

// How hot the gas is at a place relative to the fire. 0 and less is outside of the flames, about 1 is the core.
float heat_at(Fire fire, vec3 p, float time) {
    float height = p.y / fire.height;
    p.xz -= fire.lean.xz * height * height;

    // Everything is relative to the radius from here on, so that small and large fires have the same shape.
    vec3  q    = p / fire.radius;
    float away = length(q.xz);
    float sway = fire.turbulence * smoothstep(0.05, 0.9, height);
    if (away > (1.0 - LOWEST_BODY) * fire_width(clamp(height / HIGHEST_REACH, 0.29, 1.0)) + 0.78 * sway) {
        return 0.0; // saves most of the noise, because the largest part of the box is empty
    }
    // Slow swirls bend the flames, the tips the most.
    q.x += sway * 1.1 * (noise_3d(vec3(q.x * 0.6, q.y * 0.75 - 1.9 * time, q.z * 0.6)) - 0.5);
    q.z += sway * 1.1 * (noise_3d(vec3(q.z * 0.6 + 7.3, q.y * 0.75 - 1.9 * time, q.x * 0.6 + 3.1)) - 0.5);
    away = length(q.xz);

    // Flames of different height stand next to each other and take turns.
    float reach = mix(0.75, 0.3 + (HIGHEST_REACH - 0.3) * smoothstep(0.2, 0.8, noise_3d(vec3(q.xz * 2.4, time * 1.3))), min(fire.turbulence, 1.0));
    float h     = height / max(reach, 0.05);
    if (h >= 1.0) {
        return 0.0;
    }
    float body = 1.0 - away / max(fire_width(h), 1e-3);
    if (body < LOWEST_BODY) {
        return 0.0;
    }
    // Rising noise, stretched along the flames, tears them into tongues.
    vec3  tongue = vec3(q.x * 3.0, q.y * 0.75 - 3.0 * time, q.z * 3.0);
    float tear   = 0.72 * noise_3d(tongue) + 0.28 * noise_3d(tongue * 2.1 + vec3(5.2, -1.3 * time, 1.7));
    return body + fire.turbulence * (0.6 + 1.2 * h) * (tear - 0.54) * 2.1;
}

// Color of glowing soot, from dark red to a yellow that is almost white
vec3 soot_color(float heat) {
    vec3 color = mix(vec3(0.7, 0.07, 0.005), vec3(2.0, 0.42, 0.03), smoothstep(0.0, 0.35, heat));
    color      = mix(color, vec3(2.7, 1.05, 0.12), smoothstep(0.25, 0.7, heat));
    return mix(color, vec3(3.2, 1.9, 0.55), smoothstep(0.7, 1.2, heat));
}

void main() {
    // Every ray is followed once. The far sides also work for a camera inside of the box, but walls may hide them.
#ifdef REFLECTION
    if (!gl_FrontFacing) {
        discard;
    }
#else
    if (gl_FrontFacing) {
        discard;
    }
#endif
    Fire fire   = fires[v_fire];
    vec3 origin = frame.camera_position - fire.position;
    vec3 ray    = v_world_position - frame.camera_position; // 1 is at this pixel of the box
    vec3 low;
    vec3 high;
    fire_box(fire, low, high);
    vec2  range = box_range(origin, ray, low, high);
    range.y     = min(range.y, free_way());
    if (range.y <= range.x) {
        discard;
    }

    float step_size = (range.y - range.x) / float(STEPS);
    float way       = step_size * length(ray) / fire.radius;
    float t         = range.x + step_size * interleaved_noise(gl_FragCoord.xy);
    float time      = frame.time * fire.speed + dot(fire.position, vec3(3.7, 1.3, 5.1)); // so that no two fires burn alike

    // From the front to the back: the first flames hide those behind them, which keeps the tongues apart.
    vec3  color   = vec3(0.0);
    float visible = 1.0;
    for (int i = 0; i < STEPS && visible > 0.03; ++i) {
        vec3  p      = origin + ray * t;
        float heat   = heat_at(fire, p, time);
        float height = p.y / fire.height;
        if (heat > 0.0) {
            float density = smoothstep(0.0, 0.15, heat) * mix(8.0, 5.0, height) * smoothstep(0.0, 0.04, height);
            float hidden  = 1.0 - exp(-density * way);
            color += visible * hidden * soot_color(heat * (1.35 - 1.1 * height));
            visible *= 1.0 - hidden;
        }
        t += step_size;
    }
    float covered = 0.85 * (1.0 - visible);
    float fog     = fog_transmittance(frame.camera_position, v_world_position);
    out_color     = vec4(mix(frame.environment.horizon_color * covered, color * fire.intensity, fog), covered);
}
