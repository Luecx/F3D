#include "particle_emitter.h"

#include "../gpu/gpu_particle.h"
#include "../gpu/gpu_particle_settings.h"

#include <cmath>
#include <vector>

void ParticleEmitter::update(const Transformation& transform) {
    position_ = transform.global_position();

    if (!settings_buffer_) {
        settings_buffer_ = std::make_unique<SSBOData>();
        particle_buffer_ = std::make_unique<SSBOData>();
    }
    const Vec3f               direction = transform.global_xaxis() * settings.direction[0] + transform.global_yaxis() * settings.direction[1] + transform.global_zaxis() * settings.direction[2];
    const GpuParticleSettings gpu_settings(settings, position_, direction.normalised());
    settings_buffer_->set_data(&gpu_settings, sizeof(gpu_settings), GL_DYNAMIC_DRAW);

    // A slot is used again after all others, by then its particle has to be gone.
    const float longest_life = settings.lifetime * (1.0f + settings.lifetime_variation);
    const int   needed       = static_cast<int>(std::ceil(settings.rate * longest_life)) + 1;
    if (!slots_ || slots_->capacity() < needed) {
        slots_.emplace(needed);
        particle_buffer_->set_data(std::vector<GpuParticle>(static_cast<std::size_t>(needed)), GL_DYNAMIC_COPY);
    }
}

void ParticleEmitter::bind() const {
    settings_buffer_->bind(SETTINGS_BINDING);
    particle_buffer_->bind(PARTICLE_BINDING);
}
