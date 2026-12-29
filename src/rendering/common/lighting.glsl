// Lights, shadows and fog for all lit materials. Needs bindless.glsl.

#include "frame.glsl"

const float PI = 3.14159265359;

// The material at one point of the surface
struct Surface {
    vec3  position;
    vec3  normal;
    vec3  view; // towards the camera
    vec3  base_color;
    vec3  emission;
    float metallic;
    float roughness;
    float transmission;
    float occlusion;    // how much light from the surroundings arrives, 0 to 1
    vec3  translucency; // color of the light that shines through thin surfaces, 0 if none does
};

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

bool is_translucent(Surface surface) {
    return any(greaterThan(surface.translucency, vec3(0.0)));
}

// Light through a thin surface: soft all around and strongest when looking towards the light
vec3 transmit_light(Surface surface, vec3 l, vec3 radiance) {
    float around  = clamp(0.35 - 0.65 * dot(surface.normal, l), 0.0, 1.0);
    float through = pow(clamp(dot(surface.view, -l), 0.0, 1.0), 5.0);
    return surface.base_color * surface.translucency * radiance * (0.45 * around + 1.1 * through) / PI;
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

vec3 receive_light(Surface surface, vec3 l, vec3 radiance, bool translucent) {
    vec3 color = reflect_light(surface, l, radiance);
    return translucent ? color + transmit_light(surface, l, radiance) : color;
}

// How much light from the surroundings reaches this pixel. Only for opaque surfaces, the image knows no others.
float ambient_occlusion() {
    return has_texture(frame.ambient_occlusion) ? texelFetch(sampler2D(frame.ambient_occlusion), ivec2(gl_FragCoord.xy), 0).r : 1.0;
}

// Light from the sky and the ground. Smooth surfaces mirror it.
vec3 ambient_light(Surface surface) {
    vec3 around = mix(frame.environment.ambient_ground, frame.environment.ambient_sky, surface.normal.y * 0.5 + 0.5);
    vec3 color  = surface.base_color * around;
    if (frame.environment.sky_visible != 0u) {
        vec3  mirrored = reflect(-surface.view, surface.normal);
        vec3  f0       = mix(vec3(0.04), surface.base_color, surface.metallic);
        // Rough surfaces reflect less at flat angles than fresnel_schlick() says.
        float smoothness = 1.0 - surface.roughness;
        vec3  f          = f0 + max(vec3(smoothness) - f0, 0.0) * pow(1.0 - max(dot(surface.normal, surface.view), 0.0), 5.0);
        color += f * smoothness * smoothness * mix(frame.environment.ambient_ground, frame.environment.horizon_color, smoothstep(-0.1, 0.6, mirrored.y));
    }
    return color * surface.occlusion;
}

// Adds what the surface reflects of all lights to a color.
vec3 add_lights(Surface surface, vec3 color) {
    bool translucent = is_translucent(surface);

    for (int i = 0; i < frame.directional_light_count; ++i) {
        DirectionalLight light = frame.directional_lights[i];
        vec3             l     = -light.direction;
        if (dot(surface.normal, l) <= 0.0 && !translucent) {
            continue;
        }
        float bias = slope_bias(light.shadow_bias, surface.normal, l);
        float lit  = projected_shadow(light.shadow_map, light.shadow_texel_size, light.view_projection, surface.position, bias);
        color += receive_light(surface, l, light.color * light.intensity * lit, translucent);
    }

    for (int i = 0; i < frame.spot_light_count; ++i) {
        SpotLight light    = frame.spot_lights[i];
        vec3      to_light = light.position - surface.position;
        float     distance = length(to_light);
        vec3      l        = to_light / max(distance, 1e-4);
        float     cone     = clamp((dot(light.direction, -l) - light.cos_outer) / max(light.cos_inner - light.cos_outer, 1e-4), 0.0, 1.0);
        if (distance > light.range || cone <= 0.0 || (dot(surface.normal, l) <= 0.0 && !translucent)) {
            continue;
        }
        float attenuation = cone * (1.0 - distance / light.range);
        float bias        = slope_bias(light.shadow_bias, surface.normal, l);
        float lit         = projected_shadow(light.shadow_map, light.shadow_texel_size, light.view_projection, surface.position, bias);
        color += receive_light(surface, l, light.color * light.intensity * attenuation * lit, translucent);
    }

    for (int i = 0; i < frame.point_light_count; ++i) {
        PointLight light    = frame.point_lights[i];
        vec3       to_light = light.position - surface.position;
        float      distance = length(to_light);
        vec3       l        = to_light / max(distance, 1e-4);
        if (distance > light.radius || (dot(surface.normal, l) <= 0.0 && !translucent)) {
            continue;
        }
        float falloff = 1.0 - distance / light.radius;
        float lit     = point_shadow(light, surface.position, slope_bias(light.shadow_bias, surface.normal, l));
        color += receive_light(surface, l, light.color * light.intensity * falloff * falloff * lit, translucent);
    }
    return color;
}

// Linear HDR color. Tonemapping follows after the transparent pass.
vec3 evaluate_lit_color(Surface surface) {
    return add_lights(surface, ambient_light(surface) + surface.emission);
}

// How much light is left after the way through the fog. The fog gets thinner with the height.
float fog_transmittance(vec3 from, vec3 to) {
    if (frame.environment.fog_density <= 0.0) {
        return 1.0;
    }
    float falloff = max(frame.environment.fog_falloff, 1e-4);
    float climb   = falloff * (to.y - from.y);
    float average = abs(climb) < 1e-3 ? 1.0 : (1.0 - exp(-climb)) / climb;
    float amount  = frame.environment.fog_density * exp(-falloff * from.y) * average * distance(from, to);
    return exp(-min(amount, 50.0));
}

vec3 apply_fog(vec3 color, vec3 position) {
    return mix(frame.environment.horizon_color, color, fog_transmittance(frame.camera_position, position));
}
