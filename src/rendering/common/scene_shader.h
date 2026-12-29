#pragma once

#include "../../gldata/shader_program.h"
#include "../../scene/render_item.h"

#include <filesystem>
#include <string>

/**
 * @brief Base class of all shaders that draw models with materials.
 *
 * They share the vertex shader and get their data from buffers. Only what a single entity mirrors or shows is a uniform.
 */
class SceneShader : public ShaderProgram {
    public:
    /// Called before each model while the shader is active.
    virtual void load_item(const RenderItem& /*item*/) const {}

    protected:
    /// @param fragment_file_name Relative to the shader directory.
    bool init(const std::filesystem::path& shader_directory, const std::string& fragment_file_name);
};
