#pragma once

#include "../../gpu/frame_data.h"
#include "../../lighting/reflection_map.h"
#include "../../profiling/profiler.h"
#include "../../scene/environment.h"
#include "../../scene/render_scene.h"
#include "../lit/renderer_lit.h"
#include "../sky/renderer_sky.h"
#include "../water/renderer_water.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>

/**
 * @brief Draws the surroundings that entities with a Reflection mirror.
 *
 * An image is only drawn again if something in it has changed, and then at most one side per frame. New images are
 * completed at once. They show opaque parts, sky and water, but neither glass nor ambient occlusion.
 */
class RendererReflection {
    public:
    /// @param renderer_lit Draws the opaque parts. Its draw calls are counted here and then reset.
    RendererReflection(Profiler& profiler, RendererLit& renderer_lit)
        : renderer_lit_(renderer_lit)
        , renderer_water_(profiler) {}

    bool init(const std::filesystem::path& shader_directory);

    /// Needs the shadow maps. Binds frame data of its own.
    /// @param scene Its items learn which image they mirror.
    void render(RenderScene& scene, const Environment& environment, const Vec3f& background, float time);

    /// Draw calls of the last frame.
    int  draw_calls() const {
        return draw_calls_;
    }

    private:
    /// An image and what belongs into it.
    struct Target {
        ReflectionMap* map {nullptr};
        RenderScene    scene;
        Vec3f          position {0.0f, 0.0f, 0.0f};
        std::uint64_t  content {0};
    };

    /// Everything that an item sees around itself.
    Target        world_target(const RenderScene& scene, std::size_t item, std::uint64_t surroundings, float time);
    void          render_face(const Target& target, int face, const Environment& environment, const Vec3f& background, float time);

    RendererLit&                   renderer_lit_;
    RendererSky                    renderer_sky_;
    RendererWater                  renderer_water_;
    FrameData                      frame_data_;
    std::unique_ptr<ReflectionMap> sky_map_;    ///< Shared by all entities. Does not exist until one of them needs it.
    std::size_t                    next_face_ {0};    ///< Counts through the sides of all images, so that each one gets its turn.
    int                            draw_calls_ {0};
};
