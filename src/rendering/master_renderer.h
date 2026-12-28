#pragma once

#include "../core/window.h"
#include "../ecs/ecs.h"
#include "../material/material_manager.h"
#include "../math/mat.h"
#include "../resources/resource_manager.h"
#include "frame_data.h"
#include "lit_renderer.h"
#include "oit_renderer.h"
#include "render_statistics.h"
#include "scene_collector.h"
#include "shadow_renderer.h"
#include "transparent_renderer.h"

#include <filesystem>
#include <memory>
#include <string>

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

    /// Loads, draws and runs the systems until the window is closed.
    void run();

    /// Draws a single frame into the back buffer. run() does this on its own.
    void                    render_frame();

    const RenderStatistics& statistics() const {
        return statistics_;
    }

    private:
    bool init_renderers(const std::filesystem::path& shader_directory);

    // Destroyed in reverse order: first the ECS with its buffers, then the resources, the window last.
    std::unique_ptr<Window>              window_;
    std::unique_ptr<MaterialManager>     materials_;
    std::unique_ptr<ResourceManager>     resources_;
    std::unique_ptr<FrameData>           frame_data_;
    std::unique_ptr<ShadowRenderer>      shadow_renderer_;
    std::unique_ptr<LitRenderer>         lit_renderer_;
    std::unique_ptr<TransparentRenderer> transparent_renderer_;
    std::unique_ptr<OITRenderer>         oit_renderer_;
    ecs::ECS                             ecs_;

    SceneCollector                       scene_collector_;
    ecs::EntityID                        active_camera_;
    Vec3f                                background_ {0.006f, 0.015f, 0.03f};
    RenderStatistics                     statistics_;
    bool                                 warned_about_camera_ {false};
};
