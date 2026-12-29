#version 460 core

#include "../common/bindless.glsl"
#include "../common/noise.glsl"
#include "../common/lighting.glsl"
#include "terrain_material.glsl"

in vec3 v_world_position;
in vec3 v_normal;
in float v_occlusion;
flat in uint v_material;

layout(location = 0) out vec4 out_color;

// One layer at a point: color, height and the normal in world space
struct LayerSample {
    vec3  color;
    float height;
    vec3  normal;
};

LayerSample empty_layer() {
    return LayerSample(vec3(0.0), 0.0, vec3(0.0));
}

// Projection along one axis. tangent and bitangent are the directions of uv in the world.
LayerSample sample_plane(TextureLayer layer, vec2 uv, vec2 dx, vec2 dy, vec3 tangent, vec3 bitangent, vec3 normal) {
    vec4 color = sample_texture_grad(layer.albedo, uv, dx, dy);
    vec3 local = sample_texture_grad(layer.normal, uv, dx, dy).xyz * 2.0 - 1.0;
    return LayerSample(color.rgb, color.a, normal * local.z + tangent * local.x + bitangent * local.y);
}

LayerSample sample_ground(TextureLayer layer, vec2 uv, vec2 dx, vec2 dy, vec3 normal) {
    return sample_plane(layer, uv, dx, dy, vec3(1.0, 0.0, 0.0), vec3(0.0, 0.0, 1.0), normal);
}

LayerSample sample_rock(TextureLayer layer, vec3 p, vec3 dx, vec3 dy, vec3 normal) {
    vec3 weight = pow(abs(normal), vec3(4.0));
    weight /= weight.x + weight.y + weight.z;
    LayerSample result = empty_layer();
    const vec3  X      = vec3(1.0, 0.0, 0.0);
    const vec3  Y      = vec3(0.0, 1.0, 0.0);
    const vec3  Z      = vec3(0.0, 0.0, 1.0);
    for (int axis = 0; axis < 3; ++axis) {
        if (weight[axis] < 0.02) {
            continue;
        }
        LayerSample side = axis == 0   ? sample_plane(layer, p.zy, dx.zy, dy.zy, Z, Y, normal)
                           : axis == 1 ? sample_plane(layer, p.xz, dx.xz, dy.xz, X, Z, normal)
                                       : sample_plane(layer, p.xy, dx.xy, dy.xy, X, Y, normal);
        result.color += side.color * weight[axis];
        result.height += side.height * weight[axis];
        result.normal += side.normal * weight[axis];
    }
    return result;
}

// Bright lines that light draws on the ground of moving water
float caustics(vec2 p) {
    vec2  drift = vec2(noise(p * 0.7 + frame.time * 0.31), noise(p * 0.7 - frame.time * 0.27 + 17.0)) * 1.3;
    float a     = 1.0 - abs(2.0 * noise(p * 1.7 + drift + frame.time * 0.23) - 1.0);
    float b     = 1.0 - abs(2.0 * noise(p * 2.3 - drift - frame.time * 0.19 + 5.0) - 1.0);
    return pow(a * b, 5.0);
}

void main() {
    TerrainMaterial material = terrain_materials[v_material];

    vec3  normal = normalize(gl_FrontFacing ? v_normal : -v_normal);
    vec3  p      = v_world_position / material.texture_size;
    vec3  dx     = dFdx(p);
    vec3  dy     = dFdy(p);
    float above  = v_world_position.y - material.water_level;
    float patchy = fbm(v_world_position.xz * 0.12, 4);
    float detail = noise(v_world_position.xz * 1.9);

    // How much of each layer belongs here: grass, litter, rock, pebbles
    float rock    = smoothstep(material.rock_slope - 0.10, material.rock_slope + 0.10, 1.0 - normal.y + (detail - 0.5) * 0.12);
    float pebbles = 1.0 - smoothstep(0.35 * material.shore_height, material.shore_height, above + (patchy - 0.5) * 1.6 * material.shore_height + (detail - 0.5) * 0.1);
    float grass   = smoothstep(0.36, 0.64, patchy + (detail - 0.5) * 0.15 + material.grass_amount - 0.5);
    vec4  weights = vec4(grass, 1.0 - grass, 0.0, 0.0) * (1.0 - pebbles);
    weights.w     = pebbles;
    weights       = weights * (1.0 - rock) + vec4(0.0, 0.0, rock, 0.0);

    // A second turned and larger copy of the texture hides the repetition.
    const mat2 TURN  = mat2(0.79, 0.61, -0.61, 0.79) * 0.71;
    float      large = smoothstep(0.42, 0.58, fbm(v_world_position.xz * 0.35 + 40.0, 2));

    LayerSample layers[4];
    for (int i = 0; i < 4; ++i) {
        layers[i] = empty_layer();
        if (weights[i] < 0.01) {
            continue;
        }
        if (i == 2) {
            layers[i] = sample_rock(material.rock, p, dx, dy, normal);
            continue;
        }
        TextureLayer layer = i == 0 ? material.grass : (i == 1 ? material.litter : material.pebbles);
        LayerSample  close = sample_ground(layer, p.xz, dx.xz, dy.xz, normal);
        if (i != 3 && large > 0.01) {
            LayerSample other = sample_ground(layer, TURN * p.xz, TURN * dx.xz, TURN * dy.xz, normal);
            close.color       = mix(close.color, other.color, large);
            close.height      = mix(close.height, other.height, large);
            close.normal      = mix(close.normal, other.normal, large);
        }
        layers[i] = close;
    }

    // The higher layer wins, so pebbles stick out of the grass instead of fading into it.
    vec4 heights = vec4(layers[0].height, layers[1].height, layers[2].height, layers[3].height);
    vec4 blend   = mix(vec4(-1.0), weights + heights * 0.55, step(0.01, weights));
    blend        = max(blend - (max(max(blend.x, blend.y), max(blend.z, blend.w)) - 0.18), 0.0);
    blend /= dot(blend, vec4(1.0));

    vec3  color         = vec3(0.0);
    vec3  bumpy         = vec3(0.0);
    float ground_height = dot(blend, heights);
    for (int i = 0; i < 4; ++i) {
        color += layers[i].color * blend[i];
        bumpy += layers[i].normal * blend[i];
    }

    float wet = 1.0 - smoothstep(0.03, 0.03 + 0.7 * material.shore_height, above + (detail - 0.5) * 0.08);
    color *= mix(0.85 + 0.35 * patchy, 0.48, wet);
    if (above < 0.0) {
        color *= 1.0 + 5.0 * caustics(v_world_position.xz) * exp(1.2 * above) * smoothstep(0.0, 0.15, -above);
    }

    Surface surface;
    surface.position     = v_world_position;
    surface.normal       = normalize(bumpy);
    surface.view         = normalize(frame.camera_position - v_world_position);
    surface.base_color   = color;
    surface.emission     = vec3(0.0);
    surface.metallic     = 0.0;
    surface.roughness    = mix(0.92, 0.32, wet * (above > 0.0 ? 1.0 : 0.0));
    surface.transmission = 0.0;
    surface.occlusion    = v_occlusion * (0.65 + 0.35 * ground_height) * ambient_occlusion();
    surface.translucency = vec3(0.0);
    out_color            = vec4(apply_fog(evaluate_lit_color(surface), v_world_position), 1.0);
}
