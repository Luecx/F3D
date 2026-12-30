#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Draws the particles of one emitter as areas that face the camera. */
class ParticleShader : public ShaderProgram {
    public:
    /// @param for_reflection Without soft edges at surfaces, so that no depth image is needed.
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// Not for reflections.
    void load_scene_depth(const TextureData& depth) const;

    /// The particle that is drawn first.
    void load_oldest_slot(int slot) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    bool for_reflection_ {false};
    int  scene_depth_ {-1};
    int  oldest_slot_ {-1};
};
