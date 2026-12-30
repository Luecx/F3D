#version 460 core

#include "../common/fog.glsl"
#include "../common/frame.glsl"
#include "particle.glsl"

layout(std430, binding = PARTICLE_BINDING) readonly buffer ParticleBuffer {
    Particle particles[];
};

uniform int u_oldest_slot;

const float PI = 3.14159265359;

out vec2 v_uv; // -1..1
flat out vec4  v_color;
flat out vec3  v_ambient;     // light from all sides, 1 if the particle glows
flat out vec3  v_sun;         // light of the sun, 0 if the particle glows
flat out vec3  v_to_sun;      // relative to the area of the particle, z points to the camera
flat out vec2  v_noise_start; // different for every particle
flat out float v_relative_age;
flat out float v_fog;
flat out float v_distance;

void find_look(float time, out vec4 color, out float size) {
    int i = 0;
    while (i < PARTICLE_KEY_COUNT - 2 && time > settings.keys[i + 1].time) {
        ++i;
    }
    ParticleKey a = settings.keys[i];
    ParticleKey b = settings.keys[i + 1];
    float       t = clamp((time - a.time) / max(b.time - a.time, 1e-4), 0.0, 1.0);
    color         = mix(a.color, b.color, t);
    size          = mix(a.size, b.size, t);
}

vec3 light_from_all_sides(vec3 position) {
    vec3 light = mix(frame.environment.ambient_ground, frame.environment.ambient_sky, 0.6);
    for (int i = 0; i < frame.point_light_count; ++i) {
        PointLight point   = frame.point_lights[i];
        float      falloff = max(1.0 - distance(point.position, position) / point.radius, 0.0);
        light += point.color * point.intensity * falloff * falloff / (4.0 * PI); // smoke sends it on to all sides
    }
    return light;
}

void main() {
    // From the oldest to the newest one. This order never changes, so nothing flickers where particles hide each other.
    int      slot     = (u_oldest_slot + gl_InstanceID) % particles.length();
    Particle particle = particles[slot];
    v_uv              = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.0 - 1.0;
    v_relative_age    = particle.age / max(particle.lifetime, 1e-6);
    if (particle.age >= particle.lifetime) {
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0); // outside of the image
        return;
    }
    uint  seed = uint(slot) * 7919u + 13u;
    float size;
    find_look(v_relative_age, v_color, size);
    size *= varied(next_random(seed), settings.size_variation);
    v_noise_start = 100.0 * vec2(next_random(seed), next_random(seed));

    // The area faces the camera. It is turned randomly or follows the movement.
    vec3 to_camera = normalize(frame.camera_position - particle.position);
    vec3 right     = normalize(cross(abs(to_camera.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0), to_camera));
    vec3 up        = cross(to_camera, right);
    vec2 half_size = vec2(0.5 * size);
    vec3 movement  = particle.velocity - dot(particle.velocity, to_camera) * to_camera;
    float way      = length(movement) * settings.stretch;
    if (way > 1e-4) {
        up    = normalize(movement);
        right = cross(up, to_camera);
        half_size.y += 0.5 * way;
    } else {
        float angle  = 2.0 * PI * next_random(seed) + (next_random(seed) - 0.5) * particle.age;
        vec3  turned = cos(angle) * right + sin(angle) * up;
        up           = cross(to_camera, turned);
        right        = turned;
    }
    vec3 position = particle.position + right * v_uv.x * half_size.x + up * v_uv.y * half_size.y;
    gl_Position   = frame.view_projection * vec4(position, 1.0);
    v_distance    = gl_Position.w;
    v_fog         = fog_transmittance(frame.camera_position, particle.position);

    v_ambient = vec3(1.0);
    v_sun     = vec3(0.0);
    v_to_sun  = vec3(0.0, 0.0, 1.0);
    if (settings.lit != 0u) {
        v_ambient = light_from_all_sides(particle.position);
        if (frame.directional_light_count > 0) {
            DirectionalLight sun = frame.directional_lights[0];
            v_sun                = sun.color * sun.intensity / PI;
            v_to_sun             = -vec3(dot(sun.direction, right), dot(sun.direction, up), dot(sun.direction, to_camera));
        }
    }
}
