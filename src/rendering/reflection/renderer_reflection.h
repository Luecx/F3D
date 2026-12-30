#pragma once

#include "../../gpu/frame_data.h"
#include "../../lighting/reflection_map.h"
#include "../../profiling/profiler.h"
#include "../../scene/environment.h"
#include "../../scene/render_scene.h"
#include "../fire/renderer_fire.h"
#include "../hologram/renderer_hologram.h"
#include "../jet_flame/renderer_jet_flame.h"
#include "../lit/renderer_lit.h"
#include "../particles/renderer_particles.h"
#include "../shield/renderer_shield.h"
#include "../sky/renderer_sky.h"
#include "../water/renderer_water.h"

#include <cstdint>
#include <filesystem>
#include <memory>

/**
 * @brief Draws the surroundings that entities with a Reflection mirror.
 *
 * Images of the world are drawn again in every frame, see Reflection::faces_per_frame. New ones are completed at once.
 * They show opaque parts, sky, water, fire, particles, holograms and shields, but neither glass nor ambient occlusion. An entity in them mirrors its own
 * image as it is at that moment, which is mostly the one of the last frame. The image of the sky only follows changes.
 */
class RendererReflection {
    public:
    /// @param renderer_lit Draws the opaque parts. Its draw calls are counted here and then reset.
    RendererReflection(Profiler& profiler, RendererLit& renderer_lit)
        : renderer_lit_(renderer_lit)
        , renderer_water_(profiler)
        , renderer_jet_flame_(profiler)
        , renderer_fire_(profiler)
        , renderer_particles_(profiler)
        , renderer_hologram_(profiler)
        , renderer_shield_(profiler) {}

    bool init(const std::filesystem::path& shader_directory);

    /// Needs the shadow maps. Binds frame data of its own.
    /// @param scene Its items learn which image they mirror.
    void render(RenderScene& scene, const Environment& environment, const Vec3f& background, float time);

    /// Draw calls of the last frame.
    int  draw_calls() const {
        return draw_calls_;
    }

    private:
    void                           render_sky(const RenderScene& scene, const Environment& environment, const Vec3f& background, float time);

    /// Draws the next sides of an image.
    /// @param scene Everything that is seen from the position.
    void                           render_faces(ReflectionMap& map, int count, const RenderScene& scene, const Vec3f& position, const Environment& environment, const Vec3f& background, float time);

    RendererLit&                   renderer_lit_;
    RendererSky                    renderer_sky_;
    RendererWater                  renderer_water_;
    RendererJetFlame               renderer_jet_flame_;
    RendererFire                   renderer_fire_;
    RendererParticles              renderer_particles_;
    RendererHologram               renderer_hologram_;
    RendererShield                 renderer_shield_;
    FrameData                      frame_data_;
    std::unique_ptr<ReflectionMap> sky_map_;    ///< Shared by all entities. Does not exist until one of them needs it.
    std::uint64_t                  sky_content_ {0};    ///< Describes what the image of the sky shows.
    int                            draw_calls_ {0};
};
