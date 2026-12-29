#pragma once

#include "../common/scene_shader.h"

/** @brief Writes depth and normals of models. Has the same vertex shader as the materials, so the depth is equal. */
class DepthShader : public SceneShader {
    public:
    /// @param cut_out Whether to draw foliage, whose shape is in the texture of its material.
    bool init(const std::filesystem::path& shader_directory, bool cut_out = false) {
        if (cut_out) {
            define("CUT_OUT", 1);
        }
        return SceneShader::init(shader_directory, "depth/depth.frag");
    }
};
