#version 460 core

#include "../common/bindless.glsl"
#include "../common/lighting.glsl"
#include "../common/sky.glsl"
#include "water_material.glsl"

// Copy of everything that has been drawn so far
layout(bindless_sampler) uniform sampler2D u_scene_color;
layout(bindless_sampler) uniform sampler2D u_scene_depth;

in vec3 v_world_position;
in vec3 v_normal;
in vec2 v_uv;
flat in uint v_material;

layout(location = 0) out vec4 out_color;

const float WATER_F0 = 0.02;

// ---- positions on the screen

vec3 scene_position(vec2 uv) {
    float depth    = textureLod(u_scene_depth, uv, 0.0).r;
    vec4  position = frame.inverse_view_projection * vec4(vec3(uv, depth) * 2.0 - 1.0, 1.0);
    return position.xyz / position.w;
}

// The projection turns the distance w into the depth scale + offset / w.
vec2 depth_projection() {
    vec4  z     = vec4(frame.view_projection[0][2], frame.view_projection[1][2], frame.view_projection[2][2], frame.view_projection[3][2]);
    vec4  w     = vec4(frame.view_projection[0][3], frame.view_projection[1][3], frame.view_projection[2][3], frame.view_projection[3][3]);
    float scale = dot(z.xyz, w.xyz) / max(dot(w.xyz, w.xyz), 1e-6);
    return vec2(scale, z.w - scale * w.w);
}

float scene_distance(vec2 uv, vec2 projection) {
    float depth = textureLod(u_scene_depth, uv, 0.0).r * 2.0 - 1.0;
    return projection.y / min(depth - projection.x, -1e-6);
}

// ---- waves

// Slope of the surface along uv. Two groups of waves move with different speeds, so the pattern keeps changing.
vec2 wave_slope(WaterMaterial material, vec2 uv, float footprint) {
    const mat2 TURN      = mat2(0.8, 0.6, -0.6, 0.8);
    vec2       slope     = vec2(0.0);
    float      frequency = 1.0 / material.wave_length;
    float      amplitude = 1.0;
    mat2       turn      = mat2(1.0);
    for (int i = 0; i < 5; ++i) {
        float visible = 1.0 - smoothstep(0.25, 0.9, footprint * frequency); // waves smaller than a pixel only flicker
        if (visible > 0.0) {
            float speed = material.flow_speed * (0.75 + 0.22 * float(i % 3));
            vec2  a     = turn * vec2(uv.x + 0.18 * frame.time, (uv.y - speed * frame.time) * 0.6) * frequency;
            vec2  b     = turn * vec2(uv.x - 0.21 * frame.time, (uv.y - 0.6 * speed * frame.time) * 0.8) * frequency * 1.31 + 31.7;
            slope += amplitude * visible * (transpose(turn) * (noise_with_gradient(a).yz + noise_with_gradient(b).yz));
        }
        amplitude *= 0.72;
        frequency *= 2.07;
        turn = TURN * turn;
    }
    return slope * material.wave_strength;
}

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

// ---- reflection

#ifndef REFLECTION
// Follows the ray through the depth image. The alpha channel says how reliable the result is.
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
    vec2   slope       = wave_slope(material, v_uv, footprint) * smoothstep(0.0, 0.35, depth + 0.08);
    vec3   normal      = normalize(flat_normal - directions * slope);

    // Refraction: the waves shift the ground sideways. Things in front of the water must not leak into it.
    vec2  shift      = (frame.view_projection * vec4(normal - flat_normal, 0.0)).xy / max(far, 1.0) * min(depth, 1.0) * 0.55;
    vec2  refracted  = clamp(uv + shift, pixel, 1.0 - pixel);
    vec3  bottom     = scene_position(refracted);
    if (bottom.y > v_world_position.y) {
        refracted = uv;
        bottom    = ground;
    }
    float way           = distance(bottom, v_world_position) + max(v_world_position.y - bottom.y, 0.0); // to the ground and for the light down to it
    vec3  transmittance = exp(-material.absorption * way);

    vec3  sun_light = vec3(0.0);
    vec3  glints    = vec3(0.0);
    float roughness = mix(0.07, 0.22, smoothstep(5.0, 60.0, far));
    for (int i = 0; i < frame.directional_light_count; ++i) {
        DirectionalLight light = frame.directional_lights[i];
        vec3             l     = -light.direction;
        float            lit   = projected_shadow(light.shadow_map, light.shadow_texel_size, light.view_projection, v_world_position, light.shadow_bias);
        vec3             sun   = light.color * light.intensity * lit;
        sun_light += sun * max(l.y, 0.0) / PI;

        vec3  h       = normalize(view + l);
        float n_dot_l = max(dot(normal, l), 0.0);
        float n_dot_h = max(dot(normal, h), 0.0);
        float fresnel = WATER_F0 + (1.0 - WATER_F0) * pow(1.0 - max(dot(h, view), 0.0), 5.0);
        glints += sun * min(distribution_ggx(n_dot_h, roughness) * fresnel * n_dot_l / (4.0 * max(dot(normal, view), 0.08)), 12.0);
    }
    vec3 scattered = material.scatter_color * (frame.environment.ambient_sky + sun_light);
    vec3 below     = textureLod(u_scene_color, refracted, 0.0).rgb * transmittance + scattered * (1.0 - transmittance);

    // Reflection. Very steep waves would mirror something below the surface.
    vec3 mirrored = reflect(-view, normal);
    mirrored.y    = max(mirrored.y, 0.02);
    mirrored      = normalize(mirrored);
    vec3  above   = surroundings(mirrored);
#ifndef REFLECTION
    vec4 traced = trace_reflection(v_world_position, mirrored);
    above       = mix(above, traced.rgb, traced.a);
#endif
    float fresnel = WATER_F0 + (1.0 - WATER_F0) * pow(1.0 - clamp(dot(normal, view), 0.0, 1.0), 5.0);
    vec3  color   = mix(below, above, fresnel) + glints;

    // Foam where the water gets shallow, also around stones
    vec2  drift  = vec2(v_uv.x, v_uv.y - material.flow_speed * frame.time);
    float bubble = fbm(drift * 3.1 + 0.6 * fbm(drift * 1.3 + frame.time * 0.12, 2), 4);
    float shore  = 1.0 - smoothstep(0.0, 0.16, depth + (noise(drift * 0.8) - 0.5) * 0.10);
    float foam   = material.foam * smoothstep(0.62 - 0.22 * shore, 0.80 - 0.18 * shore, bubble) * shore;
    color        = mix(color, vec3(0.75) * (frame.environment.ambient_sky + sun_light), clamp(foam, 0.0, 1.0) * 0.8);

    color     = apply_fog(color, v_world_position);
    // No hard line at the shore
    out_color = vec4(mix(textureLod(u_scene_color, uv, 0.0).rgb, color, smoothstep(0.0, 0.035, depth)), 1.0);
}
