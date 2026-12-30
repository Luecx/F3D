// What rivers and the ocean have in common: how water shows the ground, mirrors the scene and shines in the sun.
// They only differ in how they move and where they foam. For fragment shaders, needs bindless.glsl.

#include "../common/lighting.glsl"
#include "../common/sky.glsl"

// Copy of everything that has been drawn so far
layout(bindless_sampler) uniform sampler2D u_scene_color;
layout(bindless_sampler) uniform sampler2D u_scene_depth;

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

// ---- small waves

// Slope of small waves along uv, about 1. They move towards positive v and those smaller than the footprint of a pixel are left out.
// Two groups of waves move with different speeds, so the pattern keeps changing.
vec2 ripple_slope(vec2 uv, float wave_length, float flow_speed, float footprint) {
    const mat2 TURN      = mat2(0.8, 0.6, -0.6, 0.8);
    vec2       slope     = vec2(0.0);
    float      frequency = 1.0 / wave_length;
    float      amplitude = 1.0;
    mat2       turn      = mat2(1.0);
    for (int i = 0; i < 5; ++i) {
        float visible = 1.0 - smoothstep(0.25, 0.9, footprint * frequency); // waves smaller than a pixel only flicker
        if (visible > 0.0) {
            float speed = flow_speed * (0.75 + 0.22 * float(i % 3));
            vec2  a     = turn * vec2(uv.x + 0.18 * frame.time, (uv.y - speed * frame.time) * 0.6) * frequency;
            vec2  b     = turn * vec2(uv.x - 0.21 * frame.time, (uv.y - 0.6 * speed * frame.time) * 0.8) * frequency * 1.31 + 31.7;
            slope += amplitude * visible * (transpose(turn) * (noise_with_gradient(a).yz + noise_with_gradient(b).yz));
        }
        amplitude *= 0.72;
        frequency *= 2.07;
        turn = TURN * turn;
    }
    return slope;
}

// ---- reflection
// Rivers and the ocean follow the mirrored ray in different ways, because their surroundings differ.

// Direction of the mirrored ray. Very steep waves would mirror something below the surface.
vec3 mirror_direction(vec3 view, vec3 normal) {
    vec3 mirrored = reflect(-view, normal);
    mirrored.y    = max(mirrored.y, 0.02);
    return normalize(mirrored);
}

// ---- light

struct WaterLight {
    vec3 sun;    // light of all directional lights that enters the water
    vec3 glints; // what the surface reflects of them
};

WaterLight water_light(vec3 position, vec3 normal, vec3 view, float roughness) {
    WaterLight result = WaterLight(vec3(0.0), vec3(0.0));
    for (int i = 0; i < frame.directional_light_count; ++i) {
        DirectionalLight light = frame.directional_lights[i];
        vec3             l     = -light.direction;
        float            lit   = projected_shadow(light.shadow_map, light.shadow_texel_size, light.view_projection, position, light.shadow_bias);
        vec3             sun   = light.color * light.intensity * lit;
        result.sun += sun * max(l.y, 0.0) / PI;

        vec3  h       = normalize(view + l);
        float n_dot_l = max(dot(normal, l), 0.0);
        float n_dot_h = max(dot(normal, h), 0.0);
        float fresnel = WATER_F0 + (1.0 - WATER_F0) * pow(1.0 - max(dot(h, view), 0.0), 5.0);
        result.glints += sun * min(distribution_ggx(n_dot_h, roughness) * fresnel * n_dot_l / (4.0 * max(dot(normal, view), 0.08)), 12.0);
    }
    return result;
}

// ---- ground

// The ground as the waves show it. tilt is how far the normal leans away from the one of calm water, scatter the light
// that comes out of deep water.
vec3 color_below(vec3 position, vec2 uv, vec3 tilt, float depth, vec3 absorption, vec3 scatter) {
    // The waves shift the ground sideways. Things in front of the water must not leak into it.
    vec2  pixel     = 1.0 / vec2(textureSize(u_scene_color, 0));
    float far       = distance(frame.camera_position, position);
    vec2  shift     = (frame.view_projection * vec4(tilt, 0.0)).xy / max(far, 1.0) * min(depth, 1.0) * 0.55;
    vec2  refracted = clamp(uv + shift, pixel, 1.0 - pixel);
    vec3  bottom    = scene_position(refracted);
    if (bottom.y > position.y) {
        refracted = uv;
        bottom    = scene_position(uv);
    }
    float way           = distance(bottom, position) + max(position.y - bottom.y, 0.0); // to the ground and for the light down to it
    vec3  transmittance = exp(-absorption * way);
    return textureLod(u_scene_color, refracted, 0.0).rgb * transmittance + scatter * (1.0 - transmittance);
}
