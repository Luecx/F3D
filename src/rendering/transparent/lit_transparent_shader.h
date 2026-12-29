#pragma once

#include "../common/scene_shader.h"

/** @brief Draws transparent PBR materials into the two images that the RendererTonemapping mixes. */
class LitTransparentShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "transparent/lit_transparent.frag");
    }
};
