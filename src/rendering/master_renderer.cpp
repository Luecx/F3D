#include "master_renderer.h"

#include "../camera/camera_controller_system.h"
#include "../gldata/gl_error.h"
#include "../gldata/gl_state.h"
#include "../gldata/window_framebuffer.h"
#include "../logging/logging.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>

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
        time_ += delta;
        frame_rate_.add_frame(delta);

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
        text_renderer_->clear();
        return;    // minimised
    }
    const int image_width  = std::max(static_cast<int>(static_cast<float>(width) * render_scale_), 1);
    const int image_height = std::max(static_cast<int>(static_cast<float>(height) * render_scale_), 1);
    if (!oit_renderer_->resize(image_width, image_height)) {
        text_renderer_->clear();
        return;
    }

    const auto  camera = CameraView::from_entity(ecs_, active_camera_, width, height);
    RenderScene scene;
    if (camera) {
        scene = scene_collector_.collect(ecs_, camera->position);
    } else if (!warned_about_camera_) {
        logging::log(logging::RENDER, logging::WARNING, "No active camera with a Transformation, nothing is drawn");
        warned_about_camera_ = true;
    }

    const auto*      controller = camera ? ecs_[active_camera_].get<CameraController>() : nullptr;
    const bool       wireframe  = controller && controller->wireframe;
    const CameraView view = camera.value_or(CameraView {});
    const Frustum    frustum(view.view_projection);
    frame_data_->upload(view, scene, environment_, static_cast<float>(time_), wireframe);
    frame_data_->bind();
    materials_->bind();
    scene.materials_revision = materials_->revision();

    shadow_renderer_->reset_draw_calls();
    lit_renderer_->reset_draw_calls();
    water_renderer_->reset_draw_calls();
    transparent_renderer_->reset_draw_calls();

    shadow_renderer_->render(scene);
    oit_renderer_->begin_opaque(background_);
    // Only models are drawn as wireframe. The passes that cover the whole image need filled triangles.
    GLState::set_wireframe(wireframe);
    lit_renderer_->render(scene, frustum);
    GLState::set_wireframe(false);
    if (environment_.sky_visible && camera) {
        sky_renderer_->render();
    }
    GLState::set_wireframe(wireframe);
    water_renderer_->render(scene, frustum, oit_renderer_->opaque());
    GLState::set_wireframe(false);
    if (environment_.light_shafts > 0.0f && environment_.fog_density > 0.0f) {
        light_shafts_renderer_->render(oit_renderer_->opaque());
    }
    oit_renderer_->begin_transparent();
    GLState::set_wireframe(wireframe);
    transparent_renderer_->render(scene, frustum);
    GLState::set_wireframe(false);
    if (antialiasing_ && antialiasing_renderer_->begin(image_width, image_height)) {
        oit_renderer_->composite(image_width, image_height);
        antialiasing_renderer_->present(width, height);
    } else {
        WindowFramebuffer::bind();
        oit_renderer_->composite(width, height);
    }
    if (controller && controller->show_frame_rate) {
        add_frame_rate();
    }
    text_renderer_->render(width, height);

    statistics_.shadow_draw_calls = shadow_renderer_->draw_calls();
    statistics_.main_draw_calls   = lit_renderer_->draw_calls() + water_renderer_->draw_calls() + transparent_renderer_->draw_calls();
    GL_ERROR_CHECK();
}

void MasterRenderer::add_frame_rate() {
    const double seconds = frame_rate_.frame_time();
    if (seconds <= 0.0) {
        return;
    }
    char content[48];
    std::snprintf(content, sizeof(content), "%.0f FPS  %.1f ms", 1.0 / seconds, seconds * 1000.0);
    Text text;
    text.content  = content;
    text.position = Vec2f {12.0f, 10.0f};
    text.size     = 22.0f;
    text_renderer_->add(text);
}

bool MasterRenderer::init_renderers(const std::filesystem::path& shader_directory) {
    shadow_renderer_       = std::make_unique<ShadowRenderer>();
    lit_renderer_          = std::make_unique<LitRenderer>();
    sky_renderer_          = std::make_unique<SkyRenderer>();
    water_renderer_        = std::make_unique<WaterRenderer>();
    light_shafts_renderer_ = std::make_unique<LightShaftsRenderer>();
    transparent_renderer_  = std::make_unique<TransparentRenderer>();
    oit_renderer_          = std::make_unique<OITRenderer>();
    antialiasing_renderer_ = std::make_unique<AntialiasingRenderer>();
    text_renderer_         = std::make_unique<TextRenderer>();
    return shadow_renderer_->init(shader_directory) && lit_renderer_->init(shader_directory) && sky_renderer_->init(shader_directory)
           && water_renderer_->init(shader_directory) && light_shafts_renderer_->init(shader_directory) && transparent_renderer_->init(shader_directory)
           && oit_renderer_->init(shader_directory) && antialiasing_renderer_->init(shader_directory)
           && text_renderer_->init(shader_directory, std::filesystem::path(F3D_ASSET_DIRECTORY) / "fonts/dejavu_sans_mono.png");
}
