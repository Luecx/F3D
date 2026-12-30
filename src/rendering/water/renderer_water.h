#pragma once

#include "../../gldata/fbo_pool.h"
#include "../renderer_scene.h"
#include "ocean_shader.h"
#include "water_shader.h"

#include <filesystem>

/**
 * @brief Draws rivers and the ocean into the opaque image.
 *
 * Water shows and mirrors what is already in the image, but a shader must not read the image it draws to. So the
 * renderer owns a copy of it. Without visible water nothing is copied.
 */
class RendererWater : public RendererScene {
    public:
    using RendererScene::RendererScene;

    /// @param for_reflection See WaterShader::init().
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false);

    /// @param target The image with all opaque parts and the sky.
    void render(const RenderScene& scene, const Frustum& frustum, FBOData& target);

    private:
    static bool has_visible_water(const RenderScene& scene, const Frustum& frustum);

    void draw(const RenderScene& scene, const Frustum& frustum, ShaderGroup group, const WaterShader& shader, const FBOData& copy);

    WaterShader water_shader_;
    OceanShader ocean_shader_;
    FBOPool     copies_ {FBOData::Formats {{GL_COLOR_ATTACHMENT0, GL_RGBA16F}, {GL_DEPTH_ATTACHMENT, GL_DEPTH_COMPONENT32F}}};
};
