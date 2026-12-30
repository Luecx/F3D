#pragma once

#include "../material/shader_group.h"
#include "../math/frustum.h"
#include "../profiling/profiler_scope.h"
#include "../scene/render_scene.h"
#include "common/scene_shader.h"

/**
 * @brief Base class of all renderers that draw models.
 *
 * Contains the only loop over the scene. Everything is drawn instanced, items outside the view are skipped.
 */
class RendererScene {
    public:
    explicit RendererScene(Profiler& profiler)
        : profiler_(profiler) {}
    virtual ~RendererScene() = default;

    /// Draw calls since the last reset.
    int draw_calls() const {
        return draw_calls_;
    }
    void reset_draw_calls() {
        draw_calls_ = 0;
    }

    protected:
    /// Draws the parts of all models that belong to a shader group.
    /// @param shader The active shader. Shaders without uniforms for single models do not need it.
    void draw_group(const RenderScene& scene, const Frustum& frustum, ShaderGroup group, const SceneShader* shader = nullptr);

    /// Whether draw_group() would draw anything.
    static bool is_group_visible(const RenderScene& scene, const Frustum& frustum, ShaderGroup group);

    /// Draws all shadow casters without materials, except for foliage.
    void draw_solid_shadow_casters(const RenderScene& scene, const Frustum& frustum);

    /// Draws the foliage of all shadow casters.
    void draw_foliage_shadow_casters(const RenderScene& scene, const Frustum& frustum);

    Profiler& profiler() const {
        return profiler_;
    }

    private:
    static bool is_visible(const RenderItem& item, const Frustum& frustum, ShaderGroup group);
    static void prepare(const RenderItem& item);
    void        add(const DrawCount& count);

    Profiler&   profiler_;
    int         draw_calls_ {0};
};
