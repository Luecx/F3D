#version 460 core

#include "../common/bindless.glsl"
#include "water_material.glsl"
#include "water_surface.glsl"

in vec3 v_world_position;
in vec3 v_normal;
in vec2 v_uv;
flat in uint v_material;

layout(location = 0) out vec4 out_color;

// Directions of u and v in the world, from screen-space derivatives
mat2x3 flow_directions(vec3 normal) {
    vec3 dp1       = dFdx(v_world_position);
    vec3 dp2       = dFdy(v_world_position);
    vec2 du1       = dFdx(v_uv);
    vec2 du2       = dFdy(v_uv);
    vec3 dp2_perp  = cross(dp2, normal);
    vec3 dp1_perp  = cross(normal, dp1);
    vec3 tangent   = dp2_perp * du1.x + dp1_perp * du2.x;
    vec3 bitangent = dp2_perp * du1.y + dp1_perp * du2.y;
    float scale    = inversesqrt(max(max(dot(tangent, tangent), dot(bitangent, bitangent)), 1e-20));
    return mat2x3(tangent * scale, bitangent * scale);
}

#ifndef REFLECTION
// Follows the ray through the depth image. The alpha channel says how reliable the result is.
// Leaves and grass are full of gaps, so a ray also hits shortly behind them. Noise hides the errors.
vec4 trace_reflection(vec3 start, vec3 direction) {
    const int   STEPS  = 34;
    const float GROWTH = 1.19;

    vec2 projection = depth_projection();
    if (projection.y >= 0.0) {
        return vec4(0.0); // not a perspective camera
    }
    float last   = 0.0;
    float length = 0.10 * (1.0 + 0.2 * interleaved_noise(gl_FragCoord.xy));
    for (int i = 0; i < STEPS; ++i) {
        vec4 clip = frame.view_projection * vec4(start + direction * length, 1.0);
        vec2 uv   = clip.xy / clip.w * 0.5 + 0.5;
        if (clip.w <= 0.0 || any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) {
            break;
        }
        float behind = clip.w - scene_distance(uv, projection);
        if (behind > 0.0 && behind < 0.4 + (length - last) * 1.5) {
            float low  = last;
            float high = length;
            for (int j = 0; j < 5; ++j) {
                float middle = 0.5 * (low + high);
                clip         = frame.view_projection * vec4(start + direction * middle, 1.0);
                uv           = clip.xy / clip.w * 0.5 + 0.5;
                if (clip.w > scene_distance(uv, projection)) {
                    high = middle;
                } else {
                    low = middle;
                }
            }
            vec2  border = smoothstep(vec2(0.0), vec2(0.08), uv) * smoothstep(vec2(0.0), vec2(0.08), 1.0 - uv);
            return vec4(textureLod(u_scene_color, uv, 0.0).rgb, border.x * border.y);
        }
        last = length;
        length *= GROWTH;
        length += 0.02;
    }
    return vec4(0.0);
}
#endif

// What the ray sees if the screen does not show it: the sky, close to the horizon trees in front of it
vec3 surroundings(vec3 direction) {
    if (frame.environment.sky_visible == 0u) {
        return mix(frame.environment.ambient_ground, frame.environment.ambient_sky, direction.y * 0.5 + 0.5);
    }
    vec3  trees = frame.environment.ambient_ground * 0.45;
    float line  = 0.30 + 0.16 * noise(vec2(atan(direction.x, direction.z) * 9.0, 0.0));
    return mix(trees, sky_color(direction, false, 3), smoothstep(line - 0.10, line + 0.14, direction.y));
}

void main() {
    WaterMaterial material = water_materials[v_material];
    vec2          pixel    = 1.0 / vec2(textureSize(u_scene_color, 0));
    vec2          uv       = gl_FragCoord.xy * pixel;

    vec3  to_camera = frame.camera_position - v_world_position;
    float far       = length(to_camera);
    vec3  view      = to_camera / far;

    // Ground below this point, without refraction
    vec3  ground = scene_position(uv);
    float depth  = max(v_world_position.y - ground.y, 0.0);

    vec3   flat_normal = normalize(v_normal);
    mat2x3 directions  = flow_directions(flat_normal);
    float  footprint   = max(length(dFdx(v_uv)), length(dFdy(v_uv)));
    vec2   slope       = ripple_slope(v_uv, material.wave_length, material.flow_speed, footprint) * material.wave_strength * smoothstep(0.0, 0.35, depth + 0.08);
    vec3   normal      = normalize(flat_normal - directions * slope);

    WaterLight light     = water_light(v_world_position, normal, view, mix(0.07, 0.22, smoothstep(5.0, 60.0, far)));
    vec3       scattered = material.scatter_color * (frame.environment.ambient_sky + light.sun);
    vec3       below     = color_below(v_world_position, uv, normal - flat_normal, depth, material.absorption, scattered);

    vec3  mirrored = mirror_direction(view, normal);
    vec3  above    = surroundings(mirrored);
#ifndef REFLECTION
    vec4 traced = trace_reflection(v_world_position, mirrored);
    above       = mix(above, traced.rgb, traced.a);
#endif
    float fresnel  = WATER_F0 + (1.0 - WATER_F0) * pow(1.0 - clamp(dot(normal, view), 0.0, 1.0), 5.0);
    vec3  color    = mix(below, above, fresnel) + light.glints;

    // Foam where the water gets shallow, also around stones
    vec2  drift  = vec2(v_uv.x, v_uv.y - material.flow_speed * frame.time);
    float bubble = fbm(drift * 3.1 + 0.6 * fbm(drift * 1.3 + frame.time * 0.12, 2), 4);
    float shore  = 1.0 - smoothstep(0.0, 0.16, depth + (noise(drift * 0.8) - 0.5) * 0.10);
    float foam   = material.foam * smoothstep(0.62 - 0.22 * shore, 0.80 - 0.18 * shore, bubble) * shore;
    color        = mix(color, vec3(0.75) * (frame.environment.ambient_sky + light.sun), clamp(foam, 0.0, 1.0) * 0.8);

    color     = apply_fog(color, v_world_position);
    // No hard line at the shore
    out_color = vec4(mix(textureLod(u_scene_color, uv, 0.0).rgb, color, smoothstep(0.0, 0.035, depth)), 1.0);
}
