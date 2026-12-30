#include "particle_simulation_shader.h"

#include "particle_defines.h"

bool ParticleSimulationShader::init(const std::filesystem::path& shader_directory) {
    define_particle_buffers(*this);
    define("PARTICLE_GROUP_SIZE", GROUP_SIZE);
    compute_file((shader_directory / "particles/particle_simulation.comp").string()).compile();
    return is_created();
}

void ParticleSimulationShader::load_step(float delta, float time, std::uint32_t seed) const {
    load_float(delta_, delta);
    load_float(time_, time);
    load_int(seed_, static_cast<int>(seed));
}

void ParticleSimulationShader::load_new_particles(const ParticleSlots::Range& slots) const {
    load_int(first_slot_, slots.first);
    load_int(new_count_, slots.count);
}

void ParticleSimulationShader::get_all_uniform_locations() {
    delta_      = get_uniform_location("u_delta");
    time_       = get_uniform_location("u_time");
    seed_       = get_uniform_location("u_seed");
    first_slot_ = get_uniform_location("u_first_slot");
    new_count_  = get_uniform_location("u_new_count");
}
