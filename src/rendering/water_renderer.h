#pragma once

#include "../gldata/fbo_data.h"
#include "../shader/water/water_shader.h"
#include "scene_renderer.h"

#include <filesystem>
#include <memory>

/**
 * @brief Draws water into the opaque image.
 *
 * Water shows and mirrors what is already in the image, but a shader must not read the image it draws to. So the
 * renderer owns a copy of it. Without visible water nothing is copied.
 */
class WaterRenderer : public SceneRenderer {
    public:
    using SceneRenderer::SceneRenderer;

    bool init(const std::filesystem::path& shader_directory);

    /// @param target The image with all opaque parts and the sky.
    void render(const RenderScene& scene, const Frustum& frustum, const FBOData& target);

    private:
    static bool              has_visible_water(const RenderScene& scene, const Frustum& frustum);
    bool                     resize(int width, int height);

    WaterShader              shader_;
    std::unique_ptr<FBOData> copy_;
    int                      width_ {0};
    int                      height_ {0};
};
