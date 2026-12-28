// Surface and lighting of the opaque and the transparent pass. Needs bindless.glsl.

#include "../common/frame.glsl"
#include "../common/material_components.glsl"
#include "pbr_material.glsl"

in vec3 v_world_position;
in vec3 v_normal;
in vec2 v_uv;
flat in uint v_material;

const float PI = 3.14159265359;

// Tangent space from screen-space derivatives, so meshes need no tangents.
vec3 apply_normal_map(vec3 normal, uvec2 normal_map) {
    vec3 dp1 = dFdx(v_world_position);
    vec3 dp2 = dFdy(v_world_position);
    vec2 du1 = dFdx(v_uv);
    vec2 du2 = dFdy(v_uv);

    vec3  dp2_perp   = cross(dp2, normal);
    vec3  dp1_perp   = cross(normal, dp1);
    vec3  tangent    = dp2_perp * du1.x + dp1_perp * du2.x;
    vec3  bitangent  = dp2_perp * du1.y + dp1_perp * du2.y;
    float max_length = max(dot(tangent, tangent), dot(bitangent, bitangent));
    if (max_length <= 0.0) {
        return normal; // no usable uv coordinates
    }

    float scale = inversesqrt(max_length);
    vec3  local = sample_texture(normal_map, v_uv).xyz * 2.0 - 1.0;
    return normalize(mat3(tangent * scale, bitangent * scale, normal) * local);
}

Surface evaluate_surface() {
    PbrMaterial material = pbr_materials[v_material];

    Surface surface;
    surface.position = v_world_position;
    surface.view     = normalize(frame.camera_position - v_world_position);
    surface.normal   = normalize(gl_FrontFacing ? v_normal : -v_normal);
    if (has_texture(material.normal_map)) {
        surface.normal = apply_normal_map(surface.normal, material.normal_map);
    }
    surface.base_color   = evaluate(material.base_color, v_uv);
    surface.emission     = evaluate(material.emission, v_uv);
    surface.metallic     = clamp(evaluate(material.metallic, v_uv), 0.0, 1.0);
    surface.roughness    = clamp(evaluate(material.roughness, v_uv), 0.04, 1.0);
    surface.transmission = clamp(evaluate(material.transmission, v_uv), 0.0, 1.0);
    return surface;
}

float distribution_ggx(float n_dot_h, float roughness) {
    float a     = roughness * roughness;
    float a2    = a * a;
    float denom = n_dot_h * n_dot_h * (a2 - 1.0) + 1.0;
    return a2 / (PI * denom * denom);
}

float geometry_schlick_ggx(float n_dot_x, float roughness) {
    float r = roughness + 1.0;
    float k = r * r / 8.0;
    return n_dot_x / (n_dot_x * (1.0 - k) + k);
}

vec3 fresnel_schlick(float cos_theta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}

// Light reflected towards the camera for light from direction l (Cook-Torrance)
vec3 reflect_light(Surface surface, vec3 l, vec3 radiance) {
    float n_dot_l = max(dot(surface.normal, l), 0.0);
    float n_dot_v = max(dot(surface.normal, surface.view), 0.0);
    vec3  h       = normalize(surface.view + l);

    vec3  f0  = mix(vec3(0.04), surface.base_color, surface.metallic);
    vec3  f   = fresnel_schlick(max(dot(h, surface.view), 0.0), f0);
    float ndf = distribution_ggx(max(dot(surface.normal, h), 0.0), surface.roughness);
    float g   = geometry_schlick_ggx(n_dot_v, surface.roughness) * geometry_schlick_ggx(n_dot_l, surface.roughness);

    vec3 specular = ndf * g * f / (4.0 * n_dot_v * n_dot_l + 0.001);
    vec3 diffuse  = (1.0 - f) * (1.0 - surface.metallic) * surface.base_color / PI;
    return (diffuse + specular) * radiance * n_dot_l;
}

// Surfaces that face away from the light need more distance to their own shadow.
float slope_bias(float bias, vec3 normal, vec3 l) {
    return bias * max(1.0 - dot(normal, l), 0.1);
}

// Average of 3x3 comparisons. 1 is fully lit. Everything outside the shadow map is lit.
float projected_shadow(uvec2 shadow_map, float texel_size, mat4 view_projection, vec3 position, float bias) {
    if (!has_texture(shadow_map)) {
        return 1.0;
    }
    vec4 projected = view_projection * vec4(position, 1.0);
    vec3 coords    = projected.xyz / projected.w * 0.5 + 0.5;
    if (any(lessThan(coords, vec3(0.0))) || any(greaterThan(coords, vec3(1.0)))) {
        return 1.0;
    }

    float lit = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float closest = textureLod(sampler2D(shadow_map), coords.xy + vec2(x, y) * texel_size, 0.0).r;
            lit += coords.z - bias <= closest ? 1.0 : 0.0;
        }
    }
    return lit / 9.0;
}

float point_shadow(PointLight light, vec3 position, float bias) {
    if (!has_texture(light.shadow_map)) {
        return 1.0;
    }
    vec3  from_light = position - light.position;
    float closest    = textureLod(samplerCube(light.shadow_map), from_light, 0.0).r * light.radius;
    return length(from_light) - bias <= closest ? 1.0 : 0.0;
}

// Linear HDR color. Tonemapping follows after the transparent pass.
vec3 evaluate_lit_color(Surface surface) {
    const float AMBIENT = 0.03;
    vec3        color   = surface.base_color * AMBIENT + surface.emission;

    for (int i = 0; i < frame.directional_light_count; ++i) {
        DirectionalLight light = frame.directional_lights[i];
        vec3             l     = -light.direction;
        if (dot(surface.normal, l) <= 0.0) {
            continue;
        }
        float bias = slope_bias(light.shadow_bias, surface.normal, l);
        float lit  = projected_shadow(light.shadow_map, light.shadow_texel_size, light.view_projection, surface.position, bias);
        color += reflect_light(surface, l, light.color * light.intensity * lit);
    }

    for (int i = 0; i < frame.spot_light_count; ++i) {
        SpotLight light    = frame.spot_lights[i];
        vec3      to_light = light.position - surface.position;
        float     distance = length(to_light);
        vec3      l        = to_light / max(distance, 1e-4);
        float     cone     = clamp((dot(light.direction, -l) - light.cos_outer) / max(light.cos_inner - light.cos_outer, 1e-4), 0.0, 1.0);
        if (distance > light.range || cone <= 0.0 || dot(surface.normal, l) <= 0.0) {
            continue;
        }
        float attenuation = cone * (1.0 - distance / light.range);
        float bias        = slope_bias(light.shadow_bias, surface.normal, l);
        float lit         = projected_shadow(light.shadow_map, light.shadow_texel_size, light.view_projection, surface.position, bias);
        color += reflect_light(surface, l, light.color * light.intensity * attenuation * lit);
    }

    for (int i = 0; i < frame.point_light_count; ++i) {
        PointLight light    = frame.point_lights[i];
        vec3       to_light = light.position - surface.position;
        float      distance = length(to_light);
        vec3       l        = to_light / max(distance, 1e-4);
        if (distance > light.radius || dot(surface.normal, l) <= 0.0) {
            continue;
        }
        float falloff = 1.0 - distance / light.radius;
        float lit     = point_shadow(light, surface.position, slope_bias(light.shadow_bias, surface.normal, l));
        color += reflect_light(surface, l, light.color * light.intensity * falloff * falloff * lit);
    }
    return color;
}
