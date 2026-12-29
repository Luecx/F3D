#pragma once

#include "../../gldata/fbo_data.h"
#include "../../gldata/vao_data.h"
#include "tonemapping_shader.h"

#include <filesystem>

/**
 * @brief Mixes the transparent parts with the main image and converts the result for the screen.
 *
 * All passes before it work with linear HDR colors.
 */
class RendererTonemapping {
    public:
    /// @param for_view See TonemappingShader::init().
    bool init(const std::filesystem::path& shader_directory, bool for_view = false);

    /// @param transparent The images of the RendererTransparent.
    /// @param target May have a different size.
    void render(const FBOData& main, const FBOData& transparent, FBOData& target);

    private:
    TonemappingShader shader_;
    VAOData           fullscreen_vao_;
};
