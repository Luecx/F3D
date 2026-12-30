#include "particle_simulation.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr double LONGEST_STEP  = 1.0 / 30.0;    ///< Longer ones would make curved ways angular.
constexpr double LONGEST_PAUSE = 10.0;          ///< Until then most particles have been replaced.

}    // namespace

bool ParticleSimulation::init(const std::filesystem::path& shader_directory) {
    return shader_.init(shader_directory);
}

void ParticleSimulation::advance_to(double time, const RenderScene& scene) {
    const double passed = std::min(time - time_.value_or(time), LONGEST_PAUSE);
    time_               = time;
    if (passed <= 0.0 || scene.particle_emitters.empty()) {
        return;
    }
    const int    steps = static_cast<int>(std::ceil(passed / LONGEST_STEP));
    const double delta = passed / steps;

    shader_.start();
    for (int i = 1; i <= steps; ++i) {
        shader_.load_step(static_cast<float>(delta), static_cast<float>(time - (steps - i) * delta), step_++);
        for (ParticleEmitter* emitter : scene.particle_emitters) {
            const float new_particles = emitter->enabled ? emitter->settings.rate * static_cast<float>(delta) : 0.0f;
            shader_.load_new_particles(emitter->slots().take(new_particles));
            emitter->bind();
            shader_.dispatch((emitter->slots().capacity() + ParticleSimulationShader::GROUP_SIZE - 1) / ParticleSimulationShader::GROUP_SIZE);
        }
    }
    shader_.stop();
}
