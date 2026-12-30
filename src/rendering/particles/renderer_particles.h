#pragma once

#include "../../gldata/fbo_data.h"
#include "../../gldata/vao_data.h"
#include "../../profiling/profiler.h"
#include "../../scene/render_scene.h"
#include "particle_shader.h"

#include <filesystem>

/**
 * @brief Draws the particles of all emitters into the finished opaque image, one draw call per emitter.
 *
 * The emitters are sorted by their distance. The particles of one emitter are not, which only shows in dense smoke with
 * strongly different colors.
 */
class RendererParticles {
    public:
    explicit RendererParticles(Profiler& profiler)
        : profiler_(profiler) {}

    /// @param for_reflection See ParticleShader::init().
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// Needs the ParticleSimulation.
    /// @param camera_position Of the same camera as the frame data.
    /// @param target The image with all opaque parts, the sky and water. Its depth is only read.
    void render(const RenderScene& scene, const Vec3f& camera_position, FBOData& target);

    private:
    Profiler&      profiler_;
    ParticleShader shader_;
    VAOData        vao_;
    FBOData        color_fbo_;    ///< The color of the target without its depth, because the shader reads that.
    bool           for_reflection_ {false};
};
