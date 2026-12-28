// The color of the sky in any direction. Used for the background, for reflections and for the fog.

#include "../common/frame.glsl"
#include "../common/noise.glsl"

// Light around the sun, without the sun itself
vec3 sun_glow(vec3 direction) {
    if (frame.directional_light_count == 0) {
        return vec3(0.0);
    }
    DirectionalLight sun   = frame.directional_lights[0];
    float            angle = max(dot(direction, -sun.direction), 0.0);
    return sun.color * sun.intensity * (0.05 * pow(angle, 6.0) + 0.10 * pow(angle, 48.0));
}

vec3 sky_without_clouds(vec3 direction) {
    float height = max(direction.y, 0.0);
    return mix(frame.environment.horizon_color, frame.environment.zenith_color, 1.0 - exp(-3.2 * height));
}

vec3 sky_color(vec3 direction, bool with_sun, int cloud_octaves) {
    vec3  color  = sky_without_clouds(direction);
    vec3  glow   = sun_glow(direction);
    float clouds = 0.0;
    if (direction.y > 0.01 && frame.environment.cloud_cover > 0.0) {
        vec2  p       = direction.xz / (direction.y + 0.12) * 1.7 + frame.time * 0.004;
        float shape   = fbm(p + 0.35 * fbm(p * 2.0, 2), cloud_octaves);
        float density = smoothstep(1.0 - frame.environment.cloud_cover, 1.12 - frame.environment.cloud_cover * 0.85, shape + 0.13);
        clouds        = density * smoothstep(0.02, 0.25, direction.y);
        vec3 lit      = frame.environment.horizon_color * 1.6 + glow * 1.5;
        vec3 dark     = mix(frame.environment.zenith_color, frame.environment.horizon_color, 0.55) * 0.95;
        color         = mix(color, mix(lit, dark, density * 0.7), clouds * 0.85);
    }
    color += glow;
    if (with_sun && frame.directional_light_count > 0) {
        DirectionalLight sun = frame.directional_lights[0];
        color += sun.color * sun.intensity * 25.0 * smoothstep(0.99985, 0.99995, dot(direction, -sun.direction)) * (1.0 - clouds);
    }
    return color;
}
