#pragma once

#include "../../gldata/fbo_pool.h"
#include "../../gldata/vao_data.h"
#include "../../profiling/profiler_scope.h"
#include "ambient_occlusion_blur_shader.h"
#include "ambient_occlusion_shader.h"

#include <filesystem>

/** @brief Computes how much light from the surroundings reaches each pixel. The lit materials read the result. */
class RendererAmbientOcclusion {
    public:
    explicit RendererAmbientOcclusion(Profiler& profiler)
        : profiler_(profiler) {}

    bool init(const std::filesystem::path& shader_directory);

    /// @param normals Depth and normals of all opaque parts.
    /// @param target Receives the visible part of the surroundings, 1 is everything. Has the same size.
    void render(const FBOData& normals, FBOData& target);

    private:
    Profiler&                  profiler_;
    AmbientOcclusionShader     shader_;
    AmbientOcclusionBlurShader blur_shader_;
    VAOData                    fullscreen_vao_;
    FBOPool                    noisy_images_ {FBOData::Formats {{GL_COLOR_ATTACHMENT0, GL_RG32F}}};
};
