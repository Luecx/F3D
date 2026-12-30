#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Computes the flames of fires on a few sheets behind each other. */
class FireShader : public ShaderProgram {
    public:
    static constexpr GLuint FIRE_BINDING = 13;

    /// @param for_reflection Without an exact end at surfaces, so that no depth image is needed.
    bool                    init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// Not for reflections.
    void                    load_scene_depth(const TextureData& depth) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    bool for_reflection_ {false};
    int  scene_depth_ {-1};
};
