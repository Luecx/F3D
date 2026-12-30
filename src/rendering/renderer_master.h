#pragma once

#include "../core/window.h"
#include "../ecs/ecs.h"
#include "../gldata/fbo_data.h"
#include "../gldata/fbo_pool.h"
#include "../gldata/window_fbo_data.h"
#include "../gpu/frame_data.h"
#include "../material/material_manager.h"
#include "../math/mat.h"
#include "../profiling/frame_rate.h"
#include "../profiling/profiler.h"
#include "../profiling/render_statistics.h"
#include "../resources/resource_manager.h"
#include "../scene/camera_view.h"
#include "../scene/environment.h"
#include "../scene/render_scene.h"
#include "../scene/scene_collector.h"
#include "ambient_occlusion/renderer_ambient_occlusion.h"
#include "antialiasing/renderer_antialiasing.h"
#include "bloom/renderer_bloom.h"
#include "depth/renderer_depth.h"
#include "light_shafts/renderer_light_shafts.h"
#include "fire/renderer_fire.h"
#include "hologram/renderer_hologram.h"
#include "jet_flame/renderer_jet_flame.h"
#include "lit/renderer_lit.h"
#include "particles/particle_simulation.h"
#include "particles/renderer_particles.h"
#include "reflection/renderer_reflection.h"
#include "shadow/renderer_shadow.h"
#include "shield/renderer_shield.h"
#include "sky/renderer_sky.h"
#include "text/renderer_text.h"
#include "tonemapping/renderer_tonemapping.h"
#include "transparent/renderer_transparent.h"
#include "water/renderer_water.h"

#include <cassert>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

/** @brief Entry point of the engine: owns the window, the resources, the scene and all renderers. */
class RendererMaster {
    public:
    /// Opens the window and compiles the shaders. Logs the reason and returns false if that fails.
    bool initialize(int width, int height, const std::string& title);
    bool initialize(const WindowSettings& settings);

    /// Only available after initialize().
    ResourceManager& resources();
    ecs::ECS&        ecs() {
        return ecs_;
    }

    void set_active_camera(ecs::EntityID camera) {
        active_camera_ = camera;
    }

    /// Linear color behind all objects.
    void set_background(const Vec3f& color) {
        background_ = color;
    }

    /// Sky, light from all sides, fog and exposure. By default there is only a little light.
    void set_environment(const Environment& environment) {
        environment_ = environment;
    }

    /// Smooths edges in the final image. Off by default.
    void set_antialiasing(bool enabled) {
        antialiasing_ = enabled;
    }

    /// Size of the rendered image relative to the window. More than 1 gives a finer image and costs time.
    void set_render_scale(float scale) {
        render_scale_ = scale;
    }

    /// The time that moves water, clouds and particles, in seconds. run() advances it.
    void set_time(double time) {
        time_ = time;
    }

    /// Shows a text in the next frame only. Systems call it once per frame for texts that stay.
    void draw_text(const Text& text) {
        assert(renderer_text_);
        renderer_text_->add(text);
    }

    /// Loads, draws and runs the systems until the window is closed.
    void run();

    /// Draws a single frame into the back buffer. run() does this on its own.
    void                    render_frame();

    const RenderStatistics& statistics() const {
        return statistics_;
    }

    /// Cost of every pass. Only measured while CameraController::show_profile is on.
    const std::vector<ProfileEntry>& profile() const {
        return profiler_->entries();
    }

    private:
    /// What the images of a frame have in common.
    struct Passes {
        bool wireframe {false};
        bool ambient_occlusion {false};
        bool sky {false};
    };

    bool init_renderers(const std::filesystem::path& shader_directory);

    void create_fbos();

    /// Selects the framebuffers with this size. They share the depth of the main image. Returns false if one cannot be created.
    bool select_fbos(int width, int height);

    /// Draws the image of every view that is visible from the active camera.
    void render_views(const CameraView& camera, RenderScene& scene, const Passes& passes);

    /// Draws everything that a camera sees into the main and the transparent framebuffer of the selected size.
    /// Needs the shadow maps and reflections.
    void render_scene(const CameraView& camera, RenderScene& scene, const Passes& passes);

    /// Draw calls of all images since the last reset, without shadows and reflections.
    void reset_draw_calls();
    int  main_draw_calls() const;

    /// Adds the frame rate to the texts, once it is known.
    void add_frame_rate();

    /// Adds the table with the cost of every pass.
    void add_profile();

    // Destroyed in reverse order: first the ECS with its buffers, then the resources, the window last.
    std::unique_ptr<Window>                   window_;
    std::unique_ptr<MaterialManager>          materials_;
    std::unique_ptr<ResourceManager>          resources_;
    std::unique_ptr<FrameData>                frame_data_;
    std::unique_ptr<Profiler>                 profiler_;

    // The framebuffers below in all sizes that a frame needs: the one of the window and those of the views.
    std::unique_ptr<FBOPool>                  normal_fbos_;
    std::unique_ptr<FBOPool>                  ao_fbos_;
    std::unique_ptr<FBOPool>                  main_fbos_;
    std::unique_ptr<FBOPool>                  transparent_fbos_;

    // What the renderers draw into, in the order of a frame. Images that only one renderer needs belong to that one.
    FBOData*                                  normal_fbo_ {nullptr};         ///< Normals and the depth of the main image.
    FBOData*                                  ao_fbo_ {nullptr};             ///< Ambient occlusion.
    FBOData*                                  main_fbo_ {nullptr};           ///< Linear HDR colors and depth.
    FBOData*                                  transparent_fbo_ {nullptr};    ///< Accumulation, revealage and the depth of the main image.
    std::unique_ptr<FBOData>                  bloom_fbo_;          ///< Glow around bright parts, half as large as the main image.
    std::unique_ptr<FBOData>                  final_fbo_;          ///< The finished image before the antialiasing.
    std::unique_ptr<WindowFBOData>            window_fbo_;

    std::unique_ptr<RendererShadow>           renderer_shadow_;
    std::unique_ptr<RendererDepth>            renderer_depth_;
    std::unique_ptr<RendererAmbientOcclusion> renderer_ambient_occlusion_;
    std::unique_ptr<RendererLit>              renderer_lit_;
    std::unique_ptr<RendererReflection>       renderer_reflection_;    ///< Uses the RendererLit.
    std::unique_ptr<RendererSky>              renderer_sky_;
    std::unique_ptr<RendererWater>            renderer_water_;
    std::unique_ptr<RendererLightShafts>      renderer_light_shafts_;
    std::unique_ptr<ParticleSimulation>       particle_simulation_;
    std::unique_ptr<RendererJetFlame>         renderer_jet_flame_;
    std::unique_ptr<RendererFire>             renderer_fire_;
    std::unique_ptr<RendererParticles>        renderer_particles_;
    std::unique_ptr<RendererTransparent>      renderer_transparent_;
    std::unique_ptr<RendererHologram>         renderer_hologram_;
    std::unique_ptr<RendererShield>           renderer_shield_;
    std::unique_ptr<RendererBloom>            renderer_bloom_;
    std::unique_ptr<RendererTonemapping>      renderer_tonemapping_;
    std::unique_ptr<RendererTonemapping>      renderer_view_tonemapping_;    ///< Finishes the images of views.
    std::unique_ptr<RendererAntialiasing>     renderer_antialiasing_;
    std::unique_ptr<RendererText>             renderer_text_;
    ecs::ECS                                  ecs_;

    SceneCollector                            scene_collector_;
    ecs::EntityID                             active_camera_;
    Vec3f                                     background_ {0.006f, 0.015f, 0.03f};
    Environment                               environment_;
    bool                                      antialiasing_ {false};
    float                                     render_scale_ {1.0f};
    double                                    time_ {0.0};
    RenderStatistics                          statistics_;
    FrameRate                                 frame_rate_;
    bool                                      warned_about_camera_ {false};
};
