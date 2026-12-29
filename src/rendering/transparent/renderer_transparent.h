#pragma once

#include "../../gldata/fbo_data.h"
#include "../renderer_scene.h"
#include "lit_transparent_shader.h"

#include <filesystem>

/**
 * @brief Draws all transparent parts.
 *
 * Uses weighted blended order-independent transparency: the order does not matter, the RendererTonemapping mixes the
 * result with the opaque image.
 */
class RendererTransparent : public RendererScene {
    public:
    using RendererScene::RendererScene;

    bool init(const std::filesystem::path& shader_directory);

    /// @param target Two color images for accumulation and revealage, which are replaced, and the depth of all opaque parts.
    void render(const RenderScene& scene, const Frustum& frustum, FBOData& target);

    private:
    LitTransparentShader shader_;
};
