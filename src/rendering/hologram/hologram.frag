#version 460 core

#include "../common/fog.glsl"
#include "hologram_glitch.glsl"
#include "hologram_material.glsl"

uniform int u_slip;

in vec3 v_world_position;
in vec3 v_normal;
in float v_height;
flat in float v_total;
flat in float v_built;
flat in float v_seed;
flat in uint v_material;

layout(location = 0) out vec4 out_color; // alpha only hides, it does not weaken the color

void main() {
    HologramMaterial material = hologram_materials[v_material];

    float lines     = v_world_position.y / material.line_distance - 1.6 * frame.time;
    float footprint = fwidth(v_world_position.y) / material.line_distance;

    // The upper end is frayed while the model builds up. A complete model has no end.
    float missing = v_total - v_built;
    float fray    = 0.05 * hash(floor(vec2(40.0 * (v_world_position.x + v_world_position.z), 14.0 * frame.time)));
    float left    = missing > 0.0 ? v_built - v_height - fray : 1e3;
    if (left < 0.0 || slip_at(v_height, material.glitch, v_seed) != u_slip) {
        discard;
    }

    vec3  normal = normalize(v_normal);
    normal       = gl_FrontFacing ? normal : -normal;
    vec3  view   = normalize(frame.camera_position - v_world_position);
    float rim    = pow(1.0 - clamp(dot(normal, view), 0.0, 1.0), 2.5);
    float shape  = 0.5 + 0.5 * dot(normal, normalize(vec3(-0.5, 0.8, 0.35))); // so that its form stays visible

    // Lines closer than some pixels would only flicker
    float line = mix(smoothstep(0.15, 0.75, 0.5 + 0.5 * cos(6.2831853 * lines)), 0.5, smoothstep(0.25, 0.6, footprint));
    float beam = fract(v_height / 1.8 - 0.32 * frame.time); // a brighter band runs upwards
    beam       = pow(beam, 14.0);
    float end  = exp(-left / 0.035) * (1.0 - 0.7 * abs(normal.y)); // flat parts would light up all at once

    float glow = (0.10 + 0.95 * shape * shape) * (0.45 + 0.55 * line) + 1.3 * rim * (0.6 + 0.4 * line) + 0.35 * beam + 1.6 * end;
    glow *= 1.0 - material.flicker * noise(vec2(19.0 * frame.time, 9.0 * v_seed));
    glow *= is_disturbed(v_seed) ? 0.8 + 0.5 * hash(vec2(current_jump(), 5.0)) : 1.0;

    vec3  light   = mix(material.color, vec3(1.0), 0.6 * smoothstep(0.7, 2.0, glow)) * glow * material.intensity;
    float covered = material.coverage * (0.75 + 0.25 * line);
    float fog     = fog_transmittance(frame.camera_position, v_world_position);
    out_color     = vec4(mix(frame.environment.horizon_color * covered, light, fog), covered);
}
