#pragma once

#include "../../gldata/shader_program.h"

#include <filesystem>
#include <string>

/**
 * @brief Base class of all shaders that draw models with materials.
 *
 * They share the vertex shader and get all data from buffers, so they have no uniforms.
 */
class SceneShader : public ShaderProgram {
    protected:
    /// @param fragment_file_name Relative to the shader directory.
    bool init(const std::filesystem::path& shader_directory, const std::string& fragment_file_name);
};
