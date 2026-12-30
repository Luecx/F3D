// The shape of the ocean. The other files only know OceanWave and ocean_wave(), so the waves may come from
// somewhere else one day, for example from the textures of a simulation.

#include "../common/frame.glsl"
#include "ocean_material.glsl"

// material is an index: a copy of the whole material with all waves would be very slow.

struct OceanWave {
    vec3  displacement;
    vec3  normal;
    float stretch;   // of the surface: less than 1 on the crests, where the water is pushed together
    float roughness; // slope of the waves that are too small for the resolution
};

// Height of the highest possible wave and how far it moves to the side. Nothing leaves this distance.
float ocean_wave_reach(uint material) {
    float height = 0.0;
    float push   = 0.0;
    for (int i = 0; i < OCEAN_WAVE_COUNT; ++i) {
        height += ocean_materials[material].waves[i].amplitude;
        push += ocean_materials[material].waves[i].push;
    }
    return length(vec2(height, push));
}

// position is a point of the calm water, resolution the distance to the next point that is asked for. Waves that need
// a finer one fade out.
OceanWave ocean_wave(uint material, vec2 position, float resolution) {
    vec3  displacement = vec3(0.0);
    vec3  along_x      = vec3(1.0, 0.0, 0.0);
    vec3  along_z      = vec3(0.0, 0.0, 1.0);
    float lost         = 0.0;
    for (int i = 0; i < OCEAN_WAVE_COUNT; ++i) {
        GerstnerWave wave    = ocean_materials[material].waves[i];
        float        number  = length(wave.wave_vector);
        float        slope   = wave.amplitude * number;
        float        visible = smoothstep(2.0, 5.0, wave.length / max(resolution, 1e-4));
        lost += 0.5 * slope * slope * (1.0 - visible * visible);
        if (visible <= 0.0) {
            continue;
        }
        vec2  direction = wave.wave_vector / number;
        float angle     = dot(wave.wave_vector, position) - wave.frequency * frame.time + wave.phase;
        float s         = sin(angle) * visible;
        float c         = cos(angle) * visible;
        displacement += vec3(-wave.push * s * direction.x, wave.amplitude * c, -wave.push * s * direction.y);

        vec3 change = vec3(-wave.push * number * c * direction.x, -slope * s, -wave.push * number * c * direction.y);
        along_x += change * direction.x;
        along_z += change * direction.y;
    }
    OceanWave result;
    result.displacement = displacement;
    result.normal       = normalize(cross(along_z, along_x));
    result.stretch      = along_x.x * along_z.z - along_x.z * along_z.x;
    result.roughness    = sqrt(lost);
    return result;
}
