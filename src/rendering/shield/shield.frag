#version 460 core

#include "../common/bindless.glsl"
#include "../common/depth.glsl"
#include "../common/fog.glsl"
#include "../common/noise.glsl"
#include "shield_material.glsl"

#ifndef REFLECTION
layout(bindless_sampler) uniform sampler2D u_scene_color; // copy of everything that has been drawn so far
layout(bindless_sampler) uniform sampler2D u_scene_depth;
#endif

uniform int   u_hit_count;
uniform vec4  u_hits[MAX_HITS]; // position in the space of the model in meters, age in seconds
uniform float u_hit_strengths[MAX_HITS];

in vec3 v_world_position;
in vec3 v_model_position; // in meters, but without the rotation and position of the object
in vec3 v_normal;
in vec3 v_model_normal;
flat in uint v_material;

layout(location = 0) out vec4 out_color; // alpha only hides, it does not weaken the color

struct Cell {
    vec3  center; // in the space of the model
    float edge;   // 1 on the line between two cells
};

// Regular hexagons with the width 1. Returns the center of the one around p and the distance to its edge.
vec3 hexagon(vec2 p) {
    const vec2 GRID = vec2(1.0, 1.7320508);
    vec2 a      = mod(p, GRID) - 0.5 * GRID;
    vec2 b      = mod(p - 0.5 * GRID, GRID) - 0.5 * GRID;
    vec2 inside = dot(a, a) < dot(b, b) ? a : b;
    vec2 side   = abs(inside);
    return vec3(p - inside, 0.5 - max(side.x, dot(side, vec2(0.5, 0.8660254))));
}

// The pattern is projected onto the surface along the three axes of the model, so it fits on every shape. Where the surface turns
// from one axis to the next one, the lines fade into each other.
Cell find_cell(float size, float footprint) {
    vec3  p       = v_model_position / size;
    vec3  weights = pow(abs(normalize(v_model_normal)), vec3(10.0));
    weights /= weights.x + weights.y + weights.z;
    float width   = max(1.5 * footprint, 0.02);

    Cell  cell    = Cell(v_model_position, 0.0);
    float largest = 0.0;
    for (int axis = 0; axis < 3; ++axis) {
        if (weights[axis] < 0.02) {
            continue;
        }
        int  u   = (axis + 1) % 3;
        int  v   = (axis + 2) % 3;
        vec3 hex = hexagon(vec2(p[u], p[v]));
        cell.edge += weights[axis] * (1.0 - smoothstep(0.02, 0.02 + width, hex.z));
        if (weights[axis] > largest) {
            largest        = weights[axis];
            cell.center    = v_model_position;
            cell.center[u] = hex.x * size;
            cell.center[v] = hex.y * size;
        }
    }
    cell.edge = mix(cell.edge, 0.12, smoothstep(0.25, 0.7, footprint)); // cells smaller than some pixels only flicker
    return cell;
}

struct Waves {
    float cells; // whole cells light up when a wave reaches them
    float front; // the thin line at the front of a wave
    vec3  push;  // how the waves tilt the surface, in the space of the model
};

Waves add_up_waves(vec3 center, float speed) {
    Waves waves = Waves(0.0, 0.0, vec3(0.0));
    for (int i = 0; i < u_hit_count; ++i) {
        float age    = u_hits[i].w;
        float radius = speed * age;
        float power  = u_hit_strengths[i] * exp(-1.5 * age) * (1.0 - smoothstep(0.7 * float(LIFETIME), float(LIFETIME), age));

        float behind = radius - distance(center, u_hits[i].xyz); // how far the front has already passed this cell
        waves.cells += power * smoothstep(-0.12, 0.05, behind) * exp(-2.6 * max(behind, 0.0));

        vec3  way   = v_model_position - u_hits[i].xyz;
        float far   = length(way);
        float ahead = far - radius;
        float front = exp(-90.0 * ahead * ahead);
        waves.front += power * front;
        waves.front += 2.5 * u_hit_strengths[i] * exp(-9.0 * age) * exp(-7.0 * far * far); // the flash of the hit itself
        waves.push += power * exp(-14.0 * ahead * ahead) * sin(9.0 * ahead) * way / max(far, 0.05);
    }
    return waves;
}

void main() {
    ShieldMaterial material  = shield_materials[v_material];
    vec3           to_camera = frame.camera_position - v_world_position;
    float          far       = length(to_camera);
    vec3           view      = to_camera / far;
    vec3           normal    = normalize(v_normal);
    normal                   = gl_FrontFacing ? normal : -normal;

    // Derivatives have to be taken before the first discard.
    Cell  cell = find_cell(material.cell_size, length(fwidth(v_model_position)) / material.cell_size);
    float line = 0.0;
#ifndef REFLECTION
    ivec2 pixel      = ivec2(gl_FragCoord.xy);
    vec2  size       = vec2(textureSize(u_scene_depth, 0));
    vec2  projection = depth_projection();
    float depth      = texelFetch(u_scene_depth, pixel, 0).r;
    float distance_w = 1.0 / gl_FragCoord.w;
    float gap        = distance_of_depth(depth, projection) - distance_w;
    if (gap < 0.0) {
        discard;
    }
    // Something cuts the shield where its surface is close to this one. Measured along the normal, the line is equally wide from
    // everywhere. The way along the ray keeps out surfaces that only lie in the same plane far behind.
    vec4  ground = frame.inverse_view_projection * vec4(vec3(gl_FragCoord.xy / size, depth) * 2.0 - 1.0, 1.0);
    float apart  = max(abs(dot(ground.xyz / ground.w - v_world_position, normal)), 0.25 * gap) / material.line_width;
    // A shield with an offset has its object close below it everywhere, so there the soft glow around the line would cover it all.
    float halo   = material.offset > 0.0 ? 0.0 : 0.30 * exp(-0.35 * apart);
    line         = 1.0 - smoothstep(0.4, 1.0, apart) + halo;
#endif

    Waves waves = add_up_waves(cell.center, material.wave_speed);

    float facing  = clamp(dot(normal, view), 0.0, 1.0);
    float rim     = pow(1.0 - facing, 3.0);
    float shimmer = noise(vec2(cell.center.x + 0.7 * cell.center.z, 1.3 * cell.center.y - 0.7 * frame.time) * 1.4);
    shimmer       = smoothstep(0.55, 0.95, shimmer);
    float side    = gl_FrontFacing ? 1.0 : 0.4; // the back only shimmers through

    float glow = 0.02 + 0.55 * rim;
    glow += material.pattern * cell.edge * (0.10 + 0.40 * rim + 0.30 * shimmer + 1.2 * waves.cells);
    glow += material.pattern * 0.06 * shimmer;
    glow += 0.55 * waves.cells + 0.9 * waves.front;
    glow = side * glow + 1.5 * line;

    // Very bright parts turn white
    vec3  light    = mix(material.color, vec3(1.0), 0.65 * smoothstep(0.7, 2.2, glow)) * glow * material.intensity;
    float covered  = clamp(0.55 * glow, 0.0, 0.8);
    float fog      = fog_transmittance(frame.camera_position, v_world_position);
    out_color      = vec4(mix(frame.environment.horizon_color * covered, light, fog), covered);

#ifndef REFLECTION
    if (gl_FrontFacing && material.distortion > 0.0) {
        // Adds the difference to the image without the shield. So the back of the shield and other shields stay visible.
        vec3 tilt    = normal * (0.10 * rim + 0.015 * cell.edge * material.pattern) + 0.30 * waves.push;
        vec2 shift   = (frame.view_projection * vec4(tilt, 0.0)).xy / far * 0.5 * material.distortion;
        vec2 bent    = clamp(gl_FragCoord.xy / size - shift, 0.5 / size, 1.0 - 0.5 / size);
        bool behind  = distance_of_depth(textureLod(u_scene_depth, bent, 0.0).r, projection) > distance_w; // things in front must not leak in
        if (behind) {
            out_color.rgb += (1.0 - covered) * (textureLod(u_scene_color, bent, 0.0).rgb - texelFetch(u_scene_color, pixel, 0).rgb);
        }
    }
#endif
}
