#version 460 core

#include "../common/bindless.glsl"
#include "../common/box.glsl"
#include "../common/depth.glsl"
#include "../common/fog.glsl"
#include "../common/noise.glsl"
#include "jet_flame.glsl"

#ifndef REFLECTION
layout(bindless_sampler) uniform sampler2D u_scene_depth;
#endif

in vec3 v_world_position;
in float v_distance;
flat in int v_jet;

layout(location = 0) out vec4 out_color; // alpha only hides, it does not weaken the color

const int   STEPS  = 28;
const float TWO_PI = 6.28318530718;

// How far the ray can go until it hits something, relative to the way to this pixel of the box.
float free_way() {
#ifdef REFLECTION
    return 1e6; // the depth test is enough for a small image
#else
    float depth = texelFetch(u_scene_depth, ivec2(gl_FragCoord.xy), 0).r;
    return distance_of_depth(depth, depth_projection()) / v_distance;
#endif
}

// Light of the core in x and of the edge in y at a place in the jet
vec2 glow(JetFlame jet, vec3 p) {
    float along = p.z / jet.length;
    // The gas streams outwards faster than the eye can follow, so only the edge flickers.
    vec2  waves  = vec2(noise(vec2(p.z / jet.radius * 1.3 - frame.time * 38.0, 3.7)), noise(vec2(p.z / jet.radius * 3.1 - frame.time * 55.0, atan(p.y, p.x) * 1.5)));
    float width  = jet.radius * mix(0.95, 0.25, along) * (1.0 + (0.5 * waves.x + 0.5 * waves.y - 0.5) * 0.9 * along);
    float away   = dot(p.xy, p.xy) / (width * width);
    float fading = pow(1.0 - along, 1.4) * smoothstep(0.0, 0.03, along);
    float shocks = 1.0;
    if (jet.shock_distance > 0.0) {
        shocks = 0.45 + 3.0 * pow(0.5 - 0.5 * cos(TWO_PI * p.z / jet.shock_distance), 4.0) * exp(-2.0 * along);
    }
    return vec2(exp(-7.0 * away) * shocks, exp(-2.2 * away)) * fading;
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
    JetFlame jet    = jet_flames[v_jet];
    mat3     axes   = jet_axes(jet);
    vec3     origin = (frame.camera_position - jet.position) * axes;
    vec3     ray    = (v_world_position - frame.camera_position) * axes; // 1 is at this pixel of the box

    vec3  low   = vec3(vec2(-BOX_WIDTH * jet.radius), 0.0);
    vec3  high  = vec3(vec2(BOX_WIDTH * jet.radius), jet.length);
    vec2  range = box_range(origin, ray, low, high);
    float start = range.x;
    float end   = min(range.y, free_way());
    if (end <= start) {
        discard;
    }

    float step_size = (end - start) / float(STEPS);
    float t         = start + step_size * interleaved_noise(gl_FragCoord.xy);
    vec2  sum       = vec2(0.0);
    for (int i = 0; i < STEPS; ++i) {
        sum += glow(jet, origin + ray * t);
        t += step_size;
    }
    sum *= step_size * length(ray) / jet.radius;

    float covered = 0.8 * (1.0 - exp(-1.5 * sum.x - 0.6 * sum.y)); // otherwise nothing would be left of its color in front of a bright sky
    float fog     = fog_transmittance(frame.camera_position, v_world_position);
    vec3  color   = jet.core_color * sum.x + jet.edge_color * sum.y;
    out_color     = vec4(mix(frame.environment.horizon_color * covered, color, fog), covered);
}
