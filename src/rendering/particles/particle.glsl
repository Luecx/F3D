// Data of an emitter. The buffer with its particles is declared by the shaders, because only one of them writes it.

// Mirrors GpuParticle in gpu/gpu_particle.h
struct Particle {
    vec3  position;
    float age;
    vec3  velocity;
    float lifetime; // the particle is gone when its age reaches it
};

// Mirrors GpuParticleKey in gpu/gpu_particle_key.h
struct ParticleKey {
    vec4  color;
    float time;
    float size;
    vec2  padding;
};

// Mirrors GpuParticleSettings in gpu/gpu_particle_settings.h
struct ParticleSettings {
    vec3        position;
    float       radius;
    vec3        direction;
    float       cos_spread;
    vec3        acceleration;
    float       drag;
    vec3        wind;
    float       turbulence;
    float       turbulence_size;
    float       speed;
    float       speed_variation;
    float       lifetime;
    float       lifetime_variation;
    float       size_variation;
    float       stretch;
    float       fraying;
    float       coverage;
    float       softness;
    uint        lit;
    uint        is_flame;
    ParticleKey keys[PARTICLE_KEY_COUNT];
};

layout(std430, binding = PARTICLE_SETTINGS_BINDING) readonly buffer ParticleSettingsBuffer {
    ParticleSettings settings;
};

// A random number in 0..1 that changes completely with the seed. The next call gives another one.
float next_random(inout uint seed) {
    seed      = seed * 747796405u + 2891336453u;
    uint word = ((seed >> ((seed >> 28u) + 4u)) ^ seed) * 277803737u;
    return float((word >> 22u) ^ word) / 4294967295.0;
}

// Moves a random number from 0..1 to 1 - variation .. 1 + variation.
float varied(float random, float variation) {
    return 1.0 + variation * (2.0 * random - 1.0);
}
