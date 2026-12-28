#pragma once

#include "../shader/shadow/shadow_shader.h"
#include "scene_renderer.h"

#include <cstdint>
#include <filesystem>

/**
 * @brief Draws the shadow maps of all lights.
 *
 * A shadow map is only drawn again if its light, a shadow caster or a material has changed. So shadows cost
 * nothing as long as nothing moves.
 */
class ShadowRenderer : public SceneRenderer {
    public:
    using SceneRenderer::SceneRenderer;

    bool init(const std::filesystem::path& shader_directory);
    void render(const RenderScene& scene);

    private:
    void         render_face(const RenderScene& scene, ShadowMap& shadow_map, int face, const Mat4f& view_projection);

    std::uint64_t scene_content_ {0};    ///< Describes all shadow casters of the current frame.

    ShadowShader solid_shader_;
    ShadowShader foliage_shader_;
};
