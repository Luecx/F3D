#pragma once

#include "../../scene/render_scene.h"
#include "particle_simulation_shader.h"

#include <cstdint>
#include <filesystem>
#include <optional>

/** @brief Moves the particles of all emitters on the GPU. The CPU only counts how many new ones there are. */
class ParticleSimulation {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// Brings all particles to this time, in seconds. The first call only sets the clock. After a pause, only the last seconds
    /// are simulated.
    void advance_to(double time, const RenderScene& scene);

    private:
    ParticleSimulationShader shader_;
    std::optional<double>    time_;
    std::uint32_t            step_ {0};
};
