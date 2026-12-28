#pragma once

#include "../gldata/fbo_data.h"
#include "../gldata/vao_data.h"
#include "../shader/antialiasing/antialiasing_shader.h"

#include <filesystem>
#include <memory>

/** @brief Receives the finished image, smooths its edges and shows it in the window. */
class AntialiasingRenderer {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// Directs the following draw calls to the image. Returns false if it cannot be created.
    bool begin(int width, int height);

    /// Draws the image into the window. Both may have different sizes.
    void present(int window_width, int window_height);

    private:
    AntialiasingShader       shader_;
    VAOData                  fullscreen_vao_;
    std::unique_ptr<FBOData> image_;
    int                      width_ {0};
    int                      height_ {0};
};
