#pragma once

#include "../scene_shader.h"

/** @brief Draws transparent PBR materials into the two images of the OITRenderer. */
class LitTransparentShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "lit/lit_transparent.frag");
    }
};
