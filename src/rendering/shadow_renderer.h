#pragma once

#include "../shader/shadow/shadow_shader.h"
#include "scene_renderer.h"

#include <filesystem>

/** @brief Draws the shadow maps of all lights. */
class ShadowRenderer : public SceneRenderer {
    public:
    bool init(const std::filesystem::path& shader_directory);
    void render(const RenderScene& scene);

    private:
    void         render_face(const RenderScene& scene, ShadowMap& shadow_map, int face, const Mat4f& view_projection);

    ShadowShader shader_;
};
