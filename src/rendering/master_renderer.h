#pragma once

#include "../core/window.h"
#include "../ecs/ecs.h"
#include "../material/material_manager.h"
#include "../math/mat.h"
#include "../resources/resource_manager.h"
#include "ambient_occlusion_renderer.h"
#include "antialiasing_renderer.h"
#include "depth_renderer.h"
#include "environment.h"
#include "frame_data.h"
#include "frame_rate.h"
#include "light_shafts_renderer.h"
#include "lit_renderer.h"
#include "oit_renderer.h"
#include "profiler.h"
#include "render_statistics.h"
#include "scene_collector.h"
#include "shadow_renderer.h"
#include "sky_renderer.h"
#include "text_renderer.h"
#include "transparent_renderer.h"
#include "water_renderer.h"

#include <cassert>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

/** @brief Entry point of the engine: owns the window, the resources, the scene and all renderers. */
class MasterRenderer {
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

    /// The time that moves water and clouds, in seconds. run() advances it.
    void set_time(double time) {
        time_ = time;
    }

    /// Shows a text in the next frame only. Systems call it once per frame for texts that stay.
    void draw_text(const Text& text) {
        assert(text_renderer_);
        text_renderer_->add(text);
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
    bool init_renderers(const std::filesystem::path& shader_directory);

    /// Puts the images of all passes together and shows the result in the window.
    void draw_final_image(int image_width, int image_height, int width, int height);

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
    std::unique_ptr<ShadowRenderer>           shadow_renderer_;
    std::unique_ptr<DepthRenderer>            depth_renderer_;
    std::unique_ptr<AmbientOcclusionRenderer> ambient_occlusion_renderer_;
    std::unique_ptr<LitRenderer>              lit_renderer_;
    std::unique_ptr<SkyRenderer>              sky_renderer_;
    std::unique_ptr<WaterRenderer>            water_renderer_;
    std::unique_ptr<LightShaftsRenderer>      light_shafts_renderer_;
    std::unique_ptr<TransparentRenderer>      transparent_renderer_;
    std::unique_ptr<OITRenderer>              oit_renderer_;
    std::unique_ptr<AntialiasingRenderer>     antialiasing_renderer_;
    std::unique_ptr<TextRenderer>             text_renderer_;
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
