#pragma once

#include "../gldata/fbo_data.h"
#include "../gldata/vao_data.h"
#include "../math/mat.h"
#include "../shader/oit/oit_composite_shader.h"

#include <filesystem>
#include <memory>

/**
 * @brief Owns the images of the opaque and the transparent pass and puts them together.
 *
 * Uses weighted blended order-independent transparency. Tonemapping happens at the very end, all
 * passes before it work with linear HDR colors.
 */
class OITRenderer {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// Creates the images again if the size changed. Returns false if that fails.
    bool resize(int width, int height);

    void begin_opaque(const Vec3f& background);
    void begin_transparent();

    /// Draws the final image into the window.
    void composite();

    private:
    OITCompositeShader       shader_;
    VAOData                  fullscreen_vao_;
    std::unique_ptr<FBOData> opaque_;
    std::unique_ptr<FBOData> transparent_;
    int                      width_ {0};
    int                      height_ {0};
};
