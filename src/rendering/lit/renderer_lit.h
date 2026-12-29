#pragma once

#include "../../gldata/fbo_data.h"
#include "../renderer_scene.h"
#include "foliage_shader.h"
#include "lit_shader.h"
#include "terrain_shader.h"
#include "unlit_shader.h"

#include <filesystem>

/** @brief Starts the main image: draws all opaque parts except for water. */
class RendererLit : public RendererScene {
    public:
    using RendererScene::RendererScene;

    bool init(const std::filesystem::path& shader_directory);

    /// @param background Linear color where nothing is drawn.
    /// @param depth_exists Whether the target already contains the depth of all parts. Otherwise it is replaced like the colors.
    void render(const RenderScene& scene, const Frustum& frustum, const Vec3f& background, bool depth_exists, FBOData& target);

    private:
    LitShader     lit_shader_;
    TerrainShader terrain_shader_;
    FoliageShader foliage_shader_;
    UnlitShader   unlit_shader_;
};
