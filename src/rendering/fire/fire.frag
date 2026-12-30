#version 460 core

#include "../common/bindless.glsl"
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

const int SHEETS = 5; // of flames behind each other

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

// How much is left to burn at a place on a sheet. 0 is outside of the flames, 1 is fresh gas at the wood.
// x and y are relative to the radius, height is relative to the height of the fire.
float flame(vec2 p, float height, float half_width, float turbulence, float time, float seed) {
    // Hot gas gets faster on its way up, which stretches everything in it.
    float along = 2.2 * pow(max(p.y, 0.0) + 0.04, 0.72);

    // Swirls push the flames to both sides, the large ones the whole fire and the small ones their edges. They rise more slowly than
    // the flames, so these bend while they pass.
    float grow  = turbulence * smoothstep(0.0, 0.8, height);
    vec2  swirl = noise_with_gradient(vec2(p.x * 0.8 + seed, along * 0.65 - 2.5 * time)).yz;
    p.x += 0.30 * grow * swirl.x + 0.10 * grow * swirl.y;
    vec2 curl = noise_with_gradient(vec2(p.x * 2.3 - seed, along * 1.5 - 5.0 * time)).yz;
    p.x += 0.13 * (0.25 * turbulence + grow) * curl.y;
    along -= 0.16 * (0.25 * turbulence + grow) * curl.x;

    // Tongues of different height stand next to each other and take turns.
    float tongue = noise(vec2(p.x * 2.1 + 3.0 * seed, 0.25 * along - 1.1 * time));
    float reach  = mix(0.8, 0.35 + 1.0 * smoothstep(0.2, 0.85, tongue), min(turbulence, 1.0));
    float h      = height / reach;
    float width  = 1.12 * half_width * (1.0 - 0.6 * smoothstep(0.0, 1.0, h)); // the air from the sides pushes them together
    float body   = 1.0 - smoothstep(0.45, 1.2, abs(p.x) / max(width, 1e-3));

    // Rising noise tears them into threads, at the top until nothing is left.
    float tear = 0.62 * noise(vec2(p.x * 4.2 + seed, along * 1.15 - 6.2 * time)) + 0.38 * noise(vec2(p.x * 9.0 - seed, along * 2.7 - 11.5 * time));
    float fuel = body * (1.0 - 0.66 * h) - turbulence * (0.85 + 0.75 * clamp(h, 0.0, 1.3)) * (tear - 0.22);
    return min(fuel, 1.6 * body); // no scraps far away from the fire
}

// Color of glowing soot, from dark red at the end of a flame to a yellow that is almost white
vec3 soot_color(float heat) {
    vec3 color = mix(vec3(0.8, 0.06, 0.003), vec3(2.2, 0.33, 0.015), smoothstep(0.0, 0.35, heat));
    color      = mix(color, vec3(3.6, 1.0, 0.07), smoothstep(0.3, 0.7, heat));
    return mix(color, vec3(6.0, 2.8, 0.45), smoothstep(0.65, 1.0, heat));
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
    Fire fire = fires[v_fire];
    vec3 ray  = v_world_position - frame.camera_position; // 1 is at this pixel of the box
    vec3 to   = fire.position - frame.camera_position;

    // The sheets always face the viewer, but they only tilt half as much, because flames stand upright.
    vec2  ahead     = normalize(to.xz + vec2(1e-5, 0.0));
    vec3  right     = vec3(-ahead.y, 0.0, ahead.x);
    float tilt      = 0.5 * clamp((to.y + 0.4 * fire.height) / max(length(to.xz), 1e-3), -2.0, 2.0);
    vec3  forward   = normalize(vec3(ahead.x, tilt, ahead.y));
    vec3  up        = cross(right, forward);
    float side_lean = dot(fire.lean, right);
    float facing    = dot(ray, forward);
    float free      = free_way();
    float time      = 1.7 * frame.time * fire.speed + dot(fire.position, vec3(3.7, 1.3, 5.1)); // so that no two fires burn alike

    // From the front to the back: the first flames weaken those behind them, which keeps the tongues apart.
    vec3  color   = vec3(0.0);
    float visible = 1.0;
    for (int i = 0; i < SHEETS && visible > 0.03; ++i) {
        float depth  = (float(i) + 0.5) / float(SHEETS) * 2.0 - 1.0; // relative to the radius
        vec3  start  = to + vec3(ahead.x, 0.0, ahead.y) * depth * fire.radius;
        float t      = dot(start, forward) / facing;
        vec3  p      = ray * t - start;
        float height = dot(p, up) / fire.height;
        if (t <= 0.0 || height <= 0.0 || height >= 1.0) {
            continue;
        }
        float x   = dot(p, right) - side_lean * height * height;
        float gap = (free - t) * length(ray) / fire.radius; // to the wall behind the sheet
        if (gap < -0.15 || abs(x) > fire.radius * (1.3 + 0.4 * fire.turbulence)) {
            continue;
        }
        float seed   = 17.3 * float(i);
        float fuel   = flame(vec2(x, height * fire.height) / fire.radius, height, sqrt(1.0 - 0.8 * depth * depth), fire.turbulence, time, seed);
        float low_edge = 0.05 + 0.03 * sin(23.0 * x / fire.radius + 2.4 * float(i)); // a straight one would be visible on the ground
        float hidden = 0.62 * smoothstep(0.0, 0.25, fuel) * smoothstep(0.0, low_edge, height) * (1.0 - smoothstep(0.85, 1.0, height)) * smoothstep(-0.15, 0.1, gap);
        color += visible * hidden * soot_color(clamp(fuel * 1.1, 0.0, 1.0));
        visible *= 1.0 - hidden;
    }
    if (visible == 1.0) {
        discard;
    }
    float covered = 0.8 * (1.0 - visible);
    float fog     = fog_transmittance(frame.camera_position, v_world_position);
    out_color     = vec4(mix(frame.environment.horizon_color * covered, color * fire.intensity, fog), covered);
}
