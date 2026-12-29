#pragma once

#include "../common/scene_shader.h"

/** @brief Draws leaves and grass. */
class FoliageShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "lit/foliage.frag");
    }
};
