#pragma once

#include "../gldata/fbo_data.h"
#include "../gldata/vao_data.h"
#include "../shader/ambient_occlusion/ambient_occlusion_blur_shader.h"
#include "../shader/ambient_occlusion/ambient_occlusion_shader.h"
#include "profiler_scope.h"

#include <filesystem>
#include <memory>

/** @brief Computes how much light from the surroundings reaches each pixel. The lit materials read the result. */
class AmbientOcclusionRenderer {
    public:
    explicit AmbientOcclusionRenderer(Profiler& profiler)
        : profiler_(profiler) {}

    bool init(const std::filesystem::path& shader_directory);

    /// Creates the images again if the size changed. Returns false if that fails.
    bool resize(int width, int height);

    /// Valid until the next resize(). Its content comes from render().
    const TextureData& image() const {
        return *image_->attachment(GL_COLOR_ATTACHMENT0);
    }

    /// @param target Contains depth and normals of all opaque parts.
    void render(const FBOData& target);

    private:
    Profiler&                  profiler_;
    AmbientOcclusionShader     shader_;
    AmbientOcclusionBlurShader blur_shader_;
    VAOData                    fullscreen_vao_;
    std::unique_ptr<FBOData>   noisy_image_;
    std::unique_ptr<FBOData>   image_;
    int                        width_ {0};
    int                        height_ {0};
};
