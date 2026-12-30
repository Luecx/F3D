// Surface of PBR materials for the opaque and the transparent pass. Needs bindless.glsl.

#include "material_components.glsl"
#include "lighting.glsl"
#include "pbr_material.glsl"
#include "reflection.glsl"
#include "burning.glsl"

in vec3 v_world_position;
in vec3 v_normal;
in vec2 v_uv;
in float v_occlusion;
flat in uint v_material;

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
    surface.occlusion    = v_occlusion;
    surface.translucency = vec3(0.0);
    burn(surface);
    return surface;
}
