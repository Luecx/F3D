#pragma once

#include "../../gldata/fbo_data.h"
#include "../../gldata/ssbo_data.h"
#include "../../gldata/vao_data.h"
#include "../../profiling/profiler.h"
#include "../../scene/render_scene.h"
#include "fire_shader.h"

#include <filesystem>

/** @brief Draws the flames of all fires and burning objects into the finished opaque image, on glowing sheets in one draw call. */
class RendererFire {
    public:
    explicit RendererFire(Profiler& profiler)
        : profiler_(profiler) {}

    /// @param for_reflection See FireShader::init().
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// @param target The image with all opaque parts, the sky and water. Its depth is only read.
    void render(const RenderScene& scene, FBOData& target);

    private:
    Profiler&      profiler_;
    FireShader shader_;
    SSBOData       buffer_;
    VAOData        vao_;
    FBOData        color_fbo_;    ///< The color of the target without its depth, because the shader reads that.
    bool           for_reflection_ {false};
};
