#pragma once

#include "../../gldata/fbo_data.h"
#include "../../gldata/vao_data.h"
#include "antialiasing_shader.h"

#include <filesystem>

/** @brief Smooths the edges of the finished image. */
class RendererAntialiasing {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// @param image The finished image after the tonemapping. The target may have a different size.
    void render(const FBOData& image, FBOData& target);

    private:
    AntialiasingShader shader_;
    VAOData            fullscreen_vao_;
};
