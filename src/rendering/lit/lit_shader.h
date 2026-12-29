#pragma once

#include "../common/scene_shader.h"

/** @brief Draws opaque PBR materials. */
class LitShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "lit/lit.frag");
    }
};
