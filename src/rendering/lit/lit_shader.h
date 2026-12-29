#pragma once

#include "../common/pbr_shader.h"

/** @brief Draws opaque PBR materials. */
class LitShader : public PbrShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "lit/lit.frag");
    }
};
