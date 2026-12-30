#version 460 core

#include "../common/bindless.glsl"
#include "ocean_waves.glsl"
#include "water_surface.glsl"

in vec3 v_world_position;
in vec2 v_calm_position;
flat in uint v_material;

layout(location = 0) out vec4 out_color;

// How deep the water is at this pixel, estimated from what lies behind it. Seen from the side the way to the ground gets
// long while the ground is hardly lower. Then the length of the way counts, also for things behind the crest of a wave.
float water_depth(vec3 ground) {
    return max(v_world_position.y - ground.y, 0.15 * distance(ground, v_world_position));
}

// Slope of the ripples as x and z. They run with the wind.
vec2 wind_ripples(float footprint) {
    const float LENGTH = 1.6;
    const float SPEED  = 0.9;
    vec2        wind   = ocean_materials[v_material].wind_direction;
    mat2        turn   = mat2(-wind.y, wind.x, wind.x, wind.y);
    return turn * ripple_slope(turn * v_calm_position, LENGTH, SPEED, footprint) * ocean_materials[v_material].ripple_strength;
}

// 1 where foam covers the water. It lies on crests that are pushed together and where the water gets shallow.
float foam_cover(OceanWave wave, float depth, float footprint) {
    vec2  position = v_calm_position;
    float crest    = smoothstep(0.80, 0.42, wave.stretch);
    float shore    = 1.0 - smoothstep(0.0, 0.55, depth + (noise(position * 0.8 + 0.15 * frame.time) - 0.5) * 0.35);
    float amount   = max(crest, shore) * ocean_materials[v_material].foam;
    if (amount <= 0.0) {
        return 0.0; // most of the surface
    }
    float bubbles = fbm(position * 2.3 + 0.8 * fbm(position * 0.9 + frame.time * 0.10, 2), 4);
    bubbles       = mix(bubbles, 0.5, smoothstep(0.2, 1.0, footprint)); // smaller than a pixel
    return amount * smoothstep(0.75 - 0.6 * amount, 1.0 - 0.6 * amount, bubbles);
}

#ifndef REFLECTION
// How far the ray is behind the scene at this length, negative in front of it. uv is its place on the screen.
float behind_scene(vec3 start, vec3 direction, float length, vec2 projection, out vec2 uv) {
    vec4 clip = frame.view_projection * vec4(start + direction * length, 1.0);
    uv        = clip.xy / clip.w * 0.5 + 0.5;
    if (clip.w <= 0.0 || any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) {
        uv = vec2(-1.0); // not on the screen
        return -1.0;
    }
    return clip.w - scene_distance(uv, projection);
}

// Follows the ray through the depth image. The alpha channel says how reliable the result is. Things in the sea are
// solid, so a ray only hits where it enters them. If it is far behind them there, it passes behind them.
vec4 trace_reflection(vec3 start, vec3 direction) {
    const int   STEPS  = 34;
    const float GROWTH = 1.19;

    vec2 projection = depth_projection();
    if (projection.y >= 0.0) {
        return vec4(0.0); // not a perspective camera
    }
    bool  was_behind = false;
    float last       = 0.0;
    float length     = 0.10;
    vec2  uv;
    for (int i = 0; i < STEPS; ++i) {
        bool behind = behind_scene(start, direction, length, projection, uv) > 0.0;
        if (uv.x < 0.0) {
            break;
        }
        if (behind && !was_behind) {
            float low  = last;
            float high = length;
            for (int j = 0; j < 8; ++j) {
                float middle = 0.5 * (low + high);
                if (behind_scene(start, direction, middle, projection, uv) > 0.0) {
                    high = middle;
                } else {
                    low = middle;
                }
            }
            if (behind_scene(start, direction, high, projection, uv) < 0.6 + 0.5 * (length - last)) {
                vec2 border = smoothstep(vec2(0.0), vec2(0.08), uv) * smoothstep(vec2(0.0), vec2(0.08), 1.0 - uv);
                return vec4(textureLod(u_scene_color, uv, 0.0).rgb, border.x * border.y);
            }
        }
        was_behind = behind;
        last       = length;
        length     = length * GROWTH + 0.02;
    }
    return vec4(0.0);
}
#endif

void main() {
    vec2 uv = gl_FragCoord.xy / vec2(textureSize(u_scene_color, 0));

    vec3  to_camera = frame.camera_position - v_world_position;
    float far       = length(to_camera);
    vec3  view      = to_camera / far;
    float depth     = water_depth(scene_position(uv));

    // The geometry only has the large waves, the light shows all that are larger than a pixel.
    const vec3 UP        = vec3(0.0, 1.0, 0.0);
    float      footprint = max(length(dFdx(v_calm_position)), length(dFdy(v_calm_position)));
    OceanWave  wave      = ocean_wave(v_material, v_calm_position, footprint);
    vec2       ripples   = wind_ripples(footprint);
    vec3       normal    = normalize(wave.normal / wave.normal.y - vec3(ripples.x, 0.0, ripples.y));

    // Waves that are too small to see make the reflections of the sun wider.
    WaterLight light     = water_light(v_world_position, normal, view, clamp(0.07 + wave.roughness, 0.07, 0.35));
    vec3       incoming  = frame.environment.ambient_sky + light.sun;
    float      thin      = clamp(wave.displacement.y / max(ocean_materials[v_material].wave_height, 0.1), 0.0, 1.0); // light shines through the crests
    vec3       scattered = ocean_materials[v_material].scatter_color * incoming * (1.0 + 0.8 * thin);
    vec3       below     = color_below(v_world_position, uv, normal - UP, depth, ocean_materials[v_material].absorption, scattered);

    // Far away the slopes that face the camera cover the others, so the water mirrors less than a flat surface.
    float fresnel  = WATER_F0 + (1.0 - WATER_F0) * pow(1.0 - clamp(dot(normal, view), 0.0, 1.0), 5.0 * exp(-2.7 * wave.roughness)) / (1.0 + 22.7 * pow(wave.roughness, 1.5));
    vec3  mirrored = mirror_direction(view, normal);
    vec3  above    = frame.environment.sky_visible != 0u ? sky_color(mirrored, false, 3) : mix(frame.environment.ambient_ground, frame.environment.ambient_sky, mirrored.y * 0.5 + 0.5);
#ifndef REFLECTION
    // Following the ray is expensive. Seen from above, the water hardly mirrors anything.
    float mirrors = smoothstep(0.025, 0.045, fresnel);
    if (mirrors > 0.0) {
        vec4 traced = trace_reflection(v_world_position, mirrored);
        above       = mix(above, traced.rgb, traced.a * mirrors);
    }
#endif
    vec3 color = mix(below, above, fresnel) + light.glints;
    color      = mix(color, vec3(0.75) * incoming, foam_cover(wave, depth, footprint));
    color      = apply_fog(color, v_world_position);

    // No hard line where the water ends
    out_color = vec4(mix(textureLod(u_scene_color, uv, 0.0).rgb, color, smoothstep(0.0, 0.06, depth)), 1.0);
}
