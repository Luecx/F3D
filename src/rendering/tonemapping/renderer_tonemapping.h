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
    /// @param bloom The image of the RendererBloom or nullptr. Views never have one.
    /// @param target May have a different size.
    void render(const FBOData& main, const FBOData& transparent, const FBOData* bloom, FBOData& target);

    private:
    bool              for_view_ {false};
    TonemappingShader shader_;
    VAOData           fullscreen_vao_;
};
