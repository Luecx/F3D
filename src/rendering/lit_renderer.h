#pragma once

#include "../shader/lit/lit_shader.h"
#include "../shader/unlit/unlit_shader.h"
#include "scene_renderer.h"

#include <filesystem>

/** @brief Draws all opaque parts, lit and unlit. */
class LitRenderer : public SceneRenderer {
    public:
    bool init(const std::filesystem::path& shader_directory);
    void render(const RenderScene& scene, const Frustum& frustum);

    private:
    LitShader   lit_shader_;
    UnlitShader unlit_shader_;
};
