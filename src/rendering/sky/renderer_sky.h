#pragma once

#include "../../gldata/fbo_data.h"
#include "../../gldata/vao_data.h"
#include "sky_shader.h"

#include <filesystem>

/** @brief Fills everything that no model covers with the sky. */
class RendererSky {
    public:
    /// @param for_reflection See SkyShader::init().
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// @param target Contains the depth of all opaque parts.
    void render(FBOData& target);

    private:
    SkyShader shader_;
    VAOData   fullscreen_vao_;
};
