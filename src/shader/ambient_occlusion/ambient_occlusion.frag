#version 460 core

#include "../common/bindless.glsl"
#include "../common/frame.glsl"

layout(bindless_sampler) uniform sampler2D u_depth;
layout(bindless_sampler) uniform sampler2D u_normal;

in vec2 v_uv;

// Visible part of the surroundings and the distance to the camera, which the blur needs to find edges
layout(location = 0) out vec2 out_visibility;

const float PI         = 3.14159265359;
const int   DIRECTIONS = 4;
const int   STEPS      = 8;
const float MAX_PIXELS = 256.0; // limits the radius very close to the camera

vec3 world_position(vec2 uv, float depth) {
    vec4 position = frame.inverse_view_projection * vec4(vec3(uv, depth) * 2.0 - 1.0, 1.0);
    return position.xyz / position.w;
}

float depth_at(ivec2 pixel) {
    return texelFetch(u_depth, clamp(pixel, ivec2(0), textureSize(u_depth, 0) - 1), 0).r;
}

vec3 position_at(ivec2 pixel) {
    return world_position((vec2(pixel) + 0.5) / vec2(textureSize(u_depth, 0)), depth_at(pixel));
}

// The highest point that hides the surroundings in one direction of the screen, as cosine of the angle to the view.
// Far away points count less, otherwise everything in front would darken what is far behind.
float find_horizon(ivec2 pixel, vec2 direction, float pixels, float offset, vec3 position, vec3 view, float radius, float lowest) {
    float horizon = lowest;
    for (int i = 0; i < STEPS; ++i) {
        float t     = (float(i) + offset) / float(STEPS);
        ivec2 other = pixel + ivec2(round(direction * max(t * t * pixels, float(i) + 1.0)));
        float depth = depth_at(other);
        if (depth >= 1.0) {
            continue; // sky
        }
        vec3  way    = position_at(other) - position;
        float length = max(length(way), 1e-5);
        float weight = clamp((radius - length) / (0.6 * radius), 0.0, 1.0);
        horizon      = max(horizon, mix(lowest, dot(way / length, view), weight));
    }
    return horizon;
}

// Ground truth ambient occlusion after Jimenez et al.: for some directions on the screen it finds the horizon on both
// sides and computes exactly how much light arrives between them, weighted by the angle to the surface.
void main() {
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    float depth = depth_at(pixel);
    if (depth >= 1.0) {
        out_visibility = vec2(1.0, 1e6);
        return;
    }
    vec2 texel    = 1.0 / vec2(textureSize(u_depth, 0));
    vec3 position = world_position(v_uv, depth);
    vec3 way      = world_position(v_uv, 0.0) - position;
    vec3 view     = normalize(way);
    vec3 right    = world_position(v_uv + vec2(texel.x, 0.0), depth) - position;
    vec3 up       = world_position(v_uv + vec2(0.0, texel.y), depth) - position;

    float radius = frame.environment.ambient_occlusion_radius;
    float size   = length(right); // of a pixel at this distance
    float pixels = radius / size;
    if (pixels > MAX_PIXELS) {
        radius *= MAX_PIXELS / pixels;
        pixels = MAX_PIXELS;
    }

    // The normals of foliage follow the crown and may point away from the camera. These are turned until they are visible.
    vec3  normal = normalize(texelFetch(u_normal, pixel, 0).xyz);
    float facing = dot(normal, view);
    normal       = facing < 0.1 ? normalize(normal + view * (0.1 - facing)) : normal;
    // Pulls the start off the surface, which hides the limited precision of the depth.
    position += view * size * 0.5;

    // 16 different patterns in blocks of 4x4 pixels. The blur averages exactly one block.
    const float ORDER[16] = float[](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);
    ivec2       cell      = pixel & 3;
    float       turn      = (ORDER[cell.y * 4 + cell.x] + 0.5) / 16.0;
    float       offset    = (ORDER[cell.x * 4 + (3 - cell.y)] + 0.5) / 16.0;

    float visibility = 0.0;
    for (int i = 0; i < DIRECTIONS; ++i) {
        float angle     = (float(i) + turn) * PI / float(DIRECTIONS);
        vec2  direction = vec2(cos(angle), sin(angle));

        // The slice through the surroundings that contains the view and this direction
        vec3  along     = normalize(right * direction.x + up * direction.y);
        along           = normalize(along - view * dot(along, view));
        vec3  axis      = cross(along, view);
        vec3  projected = normal - axis * dot(normal, axis);
        float weight    = max(length(projected), 1e-4);
        float cosine    = clamp(dot(projected, view) / weight, 0.0, 1.0);
        float tilt      = (dot(along, projected) < 0.0 ? -1.0 : 1.0) * acos(cosine);

        float front = find_horizon(pixel, direction, pixels, offset, position, view, radius, cos(tilt + 0.5 * PI));
        float back  = find_horizon(pixel, -direction, pixels, offset, position, view, radius, cos(tilt - 0.5 * PI));
        float h0    = -acos(clamp(back, -1.0, 1.0));
        float h1    = acos(clamp(front, -1.0, 1.0));
        visibility += weight * 0.25
                      * ((cosine + 2.0 * h0 * sin(tilt) - cos(2.0 * h0 - tilt)) + (cosine + 2.0 * h1 * sin(tilt) - cos(2.0 * h1 - tilt)));
    }
    visibility = clamp(visibility / float(DIRECTIONS), 0.0, 1.0);
    // Where the radius is only a few pixels there is nothing to find but noise.
    visibility     = mix(1.0, visibility, smoothstep(1.5, 5.0, pixels));
    out_visibility = vec2(pow(visibility, frame.environment.ambient_occlusion), length(way));
}
