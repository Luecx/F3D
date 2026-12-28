#include "master_renderer.h"

#include "../camera/camera_controller_system.h"
#include "../gldata/gl_error.h"
#include "../logging/logging.h"

#include <cassert>
#include <chrono>

bool MasterRenderer::initialize(int width, int height, const std::string& title) {
    WindowSettings settings;
    settings.width  = width;
    settings.height = height;
    settings.title  = title;
    return initialize(settings);
}

bool MasterRenderer::initialize(const WindowSettings& settings) {
    assert(!window_);
    window_ = Window::create(settings);
    if (!window_) {
        return false;
    }
    materials_  = std::make_unique<MaterialManager>();
    resources_  = std::make_unique<ResourceManager>(*materials_, F3D_ASSET_DIRECTORY);
    frame_data_ = std::make_unique<FrameData>();
    if (!init_renderers(F3D_SHADER_DIRECTORY)) {
        return false;
    }
    ecs_.create_system<CameraControllerSystem>(window_->native());
    return true;
}

ResourceManager& MasterRenderer::resources() {
    assert(resources_);
    return *resources_;
}

void MasterRenderer::run() {
    using Clock     = std::chrono::steady_clock;
    auto last_frame = Clock::now();

    while (!window_->should_close()) {
        const auto   now   = Clock::now();
        const double delta = std::chrono::duration<double>(now - last_frame).count();
        last_frame         = now;

        resources_->update();
        render_frame();
        window_->swap_buffers();
        window_->poll_events();
        ecs_.process(delta);
    }
}

void MasterRenderer::render_frame() {
    const int width  = window_->framebuffer_width();
    const int height = window_->framebuffer_height();
    if (width == 0 || height == 0) {
        return;    // minimised
    }
    if (!oit_renderer_->resize(width, height)) {
        return;
    }

    const auto  camera = CameraView::from_entity(ecs_, active_camera_, width, height);
    RenderScene scene;
    if (camera) {
        scene = scene_collector_.collect(ecs_);
    } else if (!warned_about_camera_) {
        logging::log(logging::RENDER, logging::WARNING, "No active camera with a Transformation, nothing is drawn");
        warned_about_camera_ = true;
    }

    const CameraView view = camera.value_or(CameraView {});
    const Frustum    frustum(view.view_projection);
    frame_data_->upload(view, scene);
    frame_data_->bind();
    materials_->bind();

    shadow_renderer_->reset_draw_calls();
    lit_renderer_->reset_draw_calls();
    transparent_renderer_->reset_draw_calls();

    shadow_renderer_->render(scene);
    oit_renderer_->begin_opaque(background_);
    lit_renderer_->render(scene, frustum);
    oit_renderer_->begin_transparent();
    transparent_renderer_->render(scene, frustum);
    oit_renderer_->composite();

    statistics_.shadow_draw_calls = shadow_renderer_->draw_calls();
    statistics_.main_draw_calls   = lit_renderer_->draw_calls() + transparent_renderer_->draw_calls();
    GL_ERROR_CHECK();
}

bool MasterRenderer::init_renderers(const std::filesystem::path& shader_directory) {
    shadow_renderer_      = std::make_unique<ShadowRenderer>();
    lit_renderer_         = std::make_unique<LitRenderer>();
    transparent_renderer_ = std::make_unique<TransparentRenderer>();
    oit_renderer_         = std::make_unique<OITRenderer>();
    return shadow_renderer_->init(shader_directory) && lit_renderer_->init(shader_directory) && transparent_renderer_->init(shader_directory)
           && oit_renderer_->init(shader_directory);
}
