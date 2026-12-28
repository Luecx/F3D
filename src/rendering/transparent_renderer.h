#pragma once

#include "../shader/lit/lit_transparent_shader.h"
#include "scene_renderer.h"

#include <filesystem>

/** @brief Draws all transparent parts. The order does not matter, the OITRenderer mixes them later. */
class TransparentRenderer : public SceneRenderer {
    public:
    using SceneRenderer::SceneRenderer;

    bool init(const std::filesystem::path& shader_directory);
    void render(const RenderScene& scene, const Frustum& frustum);

    private:
    LitTransparentShader shader_;
};
