#include "particle_defines.h"

#include "../../particles/particle_emitter.h"

void define_particle_buffers(ShaderProgram& shader) {
    shader.define("PARTICLE_KEY_COUNT", ParticleSettings::KEY_COUNT);
    shader.define("PARTICLE_SETTINGS_BINDING", ParticleEmitter::SETTINGS_BINDING);
    shader.define("PARTICLE_BINDING", ParticleEmitter::PARTICLE_BINDING);
}
