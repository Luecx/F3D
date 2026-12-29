#pragma once

#include "../common/scene_shader.h"

/** @brief Draws ground that mixes several textures. */
class TerrainShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "lit/terrain.frag");
    }
};
