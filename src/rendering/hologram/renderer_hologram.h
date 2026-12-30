#pragma once

#include "../renderer_scene.h"
#include "hologram_shader.h"

#include <filesystem>

/** @brief Draws all holograms into the finished image. Only their front is visible, so their depth is drawn first. */
class RendererHologram : public RendererScene {
    public:
    using RendererScene::RendererScene;

    bool init(const std::filesystem::path& shader_directory);

    /// @param target The image with everything that holograms can cover. They also write their depth.
    void render(const RenderScene& scene, const Frustum& frustum, FBOData& target);

    private:
    void           draw(const RenderScene& scene, const Frustum& frustum);

    HologramShader shader_;
};
