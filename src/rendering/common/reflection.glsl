// Surfaces that mirror a cube map of their surroundings. Needs lighting.glsl.

layout(bindless_sampler) uniform samplerCube u_reflection;
uniform bool u_has_reflection;

// Rough surfaces read smaller mipmaps, which are more blurred.
vec3 mirrored_light(vec3 direction, float roughness) {
    const float LARGEST_LEVEL = 6.0; // for a face of 256 pixels
    float       size          = float(textureSize(u_reflection, 0).x);
    float       rough_level   = roughness * (1.7 - 0.7 * roughness) * LARGEST_LEVEL + log2(size / 256.0);

    // Bumps and curves spread neighbouring pixels over a larger part of the image.
    float footprint = max(length(dFdx(direction)), length(dFdy(direction))) * 0.5 * size;
    vec3  light     = textureLod(u_reflection, direction, max(max(rough_level, log2(max(footprint, 1e-4))), 0.0)).rgb;

    // Mirrors that see each other would keep a broken value forever.
    const float LARGEST_LIGHT = 10000.0;
    return any(isnan(light)) ? vec3(0.0) : min(light, vec3(LARGEST_LIGHT));
}

// Part of the light from all sides that a surface mirrors (fit by Brian Karis for GGX)
vec3 mirrored_part(vec3 f0, float roughness, float n_dot_v) {
    const vec4 C0 = vec4(-1.0, -0.0275, -0.572, 0.022);
    const vec4 C1 = vec4(1.0, 0.0425, 1.04, -0.04);
    vec4       r  = roughness * C0 + C1;
    float      a  = min(r.x * r.x, exp2(-9.28 * n_dot_v)) * r.x + r.y;
    vec2       ab = vec2(-1.04, 1.04) * a + r.zw;
    return f0 * ab.x + ab.y;
}

// Like ambient_light(), but smooth surfaces show the cube map.
vec3 ambient_light_with_reflection(Surface surface) {
    vec3 around    = mix(frame.environment.ambient_ground, frame.environment.ambient_sky, surface.normal.y * 0.5 + 0.5);
    vec3 diffuse   = surface.base_color * (1.0 - surface.metallic) * around;
    vec3 f0        = mix(vec3(0.04), surface.base_color, surface.metallic);
    vec3 part      = mirrored_part(f0, surface.roughness, max(dot(surface.normal, surface.view), 0.0));
    vec3 direction = reflect(-surface.view, surface.normal);
    return (diffuse + part * mirrored_light(direction, surface.roughness)) * surface.occlusion;
}

vec3 evaluate_pbr_color(Surface surface) {
    vec3 ambient = u_has_reflection ? ambient_light_with_reflection(surface) : ambient_light(surface);
    return add_lights(surface, ambient + surface.emission);
}
