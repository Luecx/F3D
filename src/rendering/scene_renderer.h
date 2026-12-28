#pragma once

#include "../material/shader_group.h"
#include "../math/frustum.h"
#include "profiler_scope.h"
#include "render_scene.h"

/**
 * @brief Base class of all renderers that draw models.
 *
 * Contains the only loop over the scene. Everything is drawn instanced, items outside the view are skipped.
 */
class SceneRenderer {
    public:
    explicit SceneRenderer(Profiler& profiler)
        : profiler_(profiler) {}
    virtual ~SceneRenderer() = default;

    /// Draw calls since the last reset.
    int draw_calls() const {
        return draw_calls_;
    }
    void reset_draw_calls() {
        draw_calls_ = 0;
    }

    protected:
    /// Draws the parts of all models that belong to a shader group.
    void draw_group(const RenderScene& scene, const Frustum& frustum, ShaderGroup group);

    /// Draws all shadow casters without materials, except for foliage.
    void draw_solid_shadow_casters(const RenderScene& scene, const Frustum& frustum);

    /// Draws the foliage of all shadow casters.
    void draw_foliage_shadow_casters(const RenderScene& scene, const Frustum& frustum);

    Profiler& profiler() const {
        return profiler_;
    }

    private:
    static void prepare(const RenderItem& item);
    void        add(const DrawCount& count);

    Profiler&   profiler_;
    int         draw_calls_ {0};
};
