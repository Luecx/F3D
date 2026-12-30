#pragma once

#include "../../gldata/fbo_data.h"
#include "../../gldata/vao_data.h"
#include "bloom_blur_shader.h"
#include "bloom_bright_shader.h"

#include <array>
#include <filesystem>

/**
 * @brief Draws the light that bright parts of the finished scene spread around them.
 *
 * The bright parts are made smaller step by step and then added up on the way back. So small images give a wide, soft glow for
 * little time. The RendererTonemapping adds the result to the scene.
 */
class RendererBloom {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// @param transparent The images of the RendererTransparent.
    /// @param target Half as large as the main image. Is replaced.
    void render(const FBOData& main, const FBOData& transparent, FBOData& target);

    private:
    void                   blur(const FBOData& image, bool enlarge, FBOData& target);

    BloomBrightShader      bright_shader_;
    BloomBlurShader        blur_shader_;
    VAOData                fullscreen_vao_;
    std::array<FBOData, 5> levels_;    ///< Each has half the size of the one before, the first one half of the target.
};
