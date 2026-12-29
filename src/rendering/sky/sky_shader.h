#pragma once

#include "../../gldata/shader_program.h"

#include <filesystem>

/** @brief Draws the sky behind everything else. Gets its colors from the environment in the frame data. */
class SkyShader : public ShaderProgram {
    public:
    /// @param for_reflection Leaves out the sun, which the lights already mirror, and adds a ground below the horizon.
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);
};
