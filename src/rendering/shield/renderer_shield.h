#pragma once

#include "../../gldata/fbo_pool.h"
#include "../renderer_scene.h"
#include "shield_shader.h"

#include <filesystem>

/** @brief Draws all shields into the finished image, because they bend it. Without a visible shield nothing is copied. */
class RendererShield : public RendererScene {
    public:
    using RendererScene::RendererScene;

    /// @param for_reflection See ShieldShader::init().
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// @param target The image with everything that shields can cover. Its depth is only read.
    void render(const RenderScene& scene, const Frustum& frustum, FBOData& target);

    private:
    ShieldShader shader_;
    FBOPool      copies_ {FBOData::Formats {{GL_COLOR_ATTACHMENT0, GL_RGBA16F}}};
    FBOData      color_fbo_;    ///< The color of the target without its depth, because the shader reads that.
    bool         for_reflection_ {false};
};
