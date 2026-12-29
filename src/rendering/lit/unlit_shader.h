#pragma once

#include "../common/scene_shader.h"

/** @brief Draws unlit materials. */
class UnlitShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "lit/unlit.frag");
    }
};
