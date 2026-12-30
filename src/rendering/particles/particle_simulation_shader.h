#pragma once

#include "../../gldata/shader_program.h"
#include "../../particles/particle_slots.h"

#include <cstdint>
#include <filesystem>

/** @brief Creates and moves the particles of one emitter. */
class ParticleSimulationShader : public ShaderProgram {
    public:
    static constexpr int GROUP_SIZE = 64;

    bool                 init(const std::filesystem::path& shader_directory);

    /// @param delta Length of the step that ends at @p time, in seconds.
    /// @param seed  Different in every step.
    void                 load_step(float delta, float time, std::uint32_t seed) const;
    void                 load_new_particles(const ParticleSlots::Range& slots) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int delta_ {-1};
    int time_ {-1};
    int seed_ {-1};
    int first_slot_ {-1};
    int new_count_ {-1};
};
