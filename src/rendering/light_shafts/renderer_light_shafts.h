#pragma once

#include "../../gldata/fbo_pool.h"
#include "../../gldata/vao_data.h"
#include "../../profiling/profiler_scope.h"
#include "light_shafts_apply_shader.h"
#include "light_shafts_shader.h"

#include <filesystem>

/** @brief Adds the sunlight that shines through the fog between the shadows. Works with half the resolution. */
class RendererLightShafts {
    public:
    explicit RendererLightShafts(Profiler& profiler)
        : profiler_(profiler) {}

    bool init(const std::filesystem::path& shader_directory);

    /// @param target The image with all opaque parts. Needs a depth attachment.
    void render(FBOData& target);

    private:
    Profiler&              profiler_;
    LightShaftsShader      shader_;
    LightShaftsApplyShader apply_shader_;
    VAOData                fullscreen_vao_;
    FBOPool                images_ {FBOData::Formats {{GL_COLOR_ATTACHMENT0, GL_RGBA16F}}};
};
