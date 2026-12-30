#pragma once

#include "water_shader.h"

/** @brief Draws the ocean: divides its triangles by their distance to the camera and moves them with the waves. */
class OceanShader : public WaterShader {
    public:
    /// @param for_reflection See WaterShader::init(). Also divides the triangles less.
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);
};
