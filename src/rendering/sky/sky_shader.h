#pragma once

#include "../../gldata/shader_program.h"

#include <filesystem>

/** @brief Draws the sky behind everything else. Gets its colors from the environment in the frame data. */
class SkyShader : public ShaderProgram {
    public:
    bool init(const std::filesystem::path& shader_directory);
};
