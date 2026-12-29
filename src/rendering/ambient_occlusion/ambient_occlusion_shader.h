#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Computes from depth and normals how much of its surroundings each pixel sees. */
class AmbientOcclusionShader : public ShaderProgram {
    public:
    bool init(const std::filesystem::path& shader_directory);

    void load_scene(const TextureData& depth, const TextureData& normal) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int depth_ {-1};
    int normal_ {-1};
};
