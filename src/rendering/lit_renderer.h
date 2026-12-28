#pragma once

#include "../shader/foliage/foliage_shader.h"
#include "../shader/lit/lit_shader.h"
#include "../shader/terrain/terrain_shader.h"
#include "../shader/unlit/unlit_shader.h"
#include "scene_renderer.h"

#include <filesystem>

/** @brief Draws all opaque parts except for water. */
class LitRenderer : public SceneRenderer {
    public:
    using SceneRenderer::SceneRenderer;

    bool init(const std::filesystem::path& shader_directory);

    /// @param depth_exists Whether the depth of all parts has been drawn already.
    void render(const RenderScene& scene, const Frustum& frustum, bool depth_exists);

    private:
    LitShader     lit_shader_;
    TerrainShader terrain_shader_;
    FoliageShader foliage_shader_;
    UnlitShader   unlit_shader_;
};
