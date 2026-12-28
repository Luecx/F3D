#pragma once

#include "../shader/depth/depth_shader.h"
#include "scene_renderer.h"

#include <filesystem>

/**
 * @brief Draws depth and normals of all opaque parts except for water, before they get their colors.
 *
 * The normals go to the color image. Effects that change the lighting need both for the whole image. Afterwards only visible pixels are lit.
 */
class DepthRenderer : public SceneRenderer {
    public:
    using SceneRenderer::SceneRenderer;

    bool init(const std::filesystem::path& shader_directory);
    void render(const RenderScene& scene, const Frustum& frustum);

    private:
    DepthShader solid_shader_;
    DepthShader foliage_shader_;
};
