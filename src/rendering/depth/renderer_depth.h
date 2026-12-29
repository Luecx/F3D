#pragma once

#include "../../gldata/fbo_data.h"
#include "../renderer_scene.h"
#include "depth_shader.h"

#include <filesystem>

/**
 * @brief Draws depth and normals of all opaque parts except for water, before they get their colors.
 *
 * Effects that change the lighting need both for the whole image. Afterwards only visible pixels are lit.
 */
class RendererDepth : public RendererScene {
    public:
    using RendererScene::RendererScene;

    bool init(const std::filesystem::path& shader_directory);

    /// @param target Receives the normals as color. Its old content is replaced.
    void render(const RenderScene& scene, const Frustum& frustum, FBOData& target);

    private:
    DepthShader solid_shader_;
    DepthShader foliage_shader_;
};
