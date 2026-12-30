#include "renderer_master.h"

#include "../camera/camera_controller_system.h"
#include "../gldata/gl_error.h"
#include "../gldata/gl_state.h"
#include "../logging/logging.h"
#include "../profiling/profile_table.h"
#include "../profiling/profiler_scope.h"
#include "../scene/visible_views.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>

bool RendererMaster::initialize(int width, int height, const std::string& title) {
    WindowSettings settings;
    settings.width  = width;
    settings.height = height;
    settings.title  = title;
    return initialize(settings);
}

bool RendererMaster::initialize(const WindowSettings& settings) {
    assert(!window_);
    window_ = Window::create(settings);
    if (!window_) {
        return false;
    }
    materials_  = std::make_unique<MaterialManager>();
    resources_  = std::make_unique<ResourceManager>(*materials_, F3D_ASSET_DIRECTORY);
    frame_data_ = std::make_unique<FrameData>();
    create_fbos();
    if (!init_renderers(F3D_SHADER_DIRECTORY)) {
        return false;
    }
    ecs_.create_system<CameraControllerSystem>(window_->native());
    return true;
}

ResourceManager& RendererMaster::resources() {
    assert(resources_);
    return *resources_;
}

void RendererMaster::run() {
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

void RendererMaster::render_frame() {
    const int width  = window_->framebuffer_width();
    const int height = window_->framebuffer_height();
    if (width == 0 || height == 0) {
        renderer_text_->clear();
        return;    // minimised
    }
    const int image_width  = std::max(static_cast<int>(static_cast<float>(width) * render_scale_), 1);
    const int image_height = std::max(static_cast<int>(static_cast<float>(height) * render_scale_), 1);
    window_fbo_->set_size(width, height);

    const auto  camera     = CameraView::from_entity(ecs_, active_camera_, width, height);
    const auto* controller = camera ? ecs_[active_camera_].get<CameraController>() : nullptr;
    profiler_->set_enabled(controller && controller->show_profile);
    profiler_->begin_frame();

    profiler_->begin("Scene and buffers");
    RenderScene scene;
    if (camera) {
        scene = scene_collector_.collect(ecs_, camera->position);
    } else if (!warned_about_camera_) {
        logging::log(logging::RENDER, logging::WARNING, "No active camera with a Transformation, nothing is drawn");
        warned_about_camera_ = true;
    }
    materials_->bind();
    scene.materials_revision = materials_->revision();
    const CameraView view    = camera.value_or(CameraView {});
    scene.set_viewer(view.position);
    profiler_->end();

    Passes passes;
    passes.wireframe         = controller && controller->wireframe;
    passes.sky               = camera && environment_.sky_visible;
    // The edges of a wireframe hide nothing.
    passes.ambient_occlusion = camera && !passes.wireframe && environment_.ambient_occlusion > 0.0f && (!controller || controller->ambient_occlusion);

    // The last argument is always the framebuffer that a renderer draws into. Shadow maps belong to their lights,
    // reflections and the images of views to their entities. All images share the shadow maps.
    {
        const ProfilerScope scope(*profiler_, "Shadows");
        renderer_shadow_->reset_draw_calls();
        renderer_shadow_->render(scene);
    }
    {
        const ProfilerScope scope(*profiler_, "Particle simulation");
        particle_simulation_->advance_to(time_, scene);
    }
    {
        const ProfilerScope scope(*profiler_, "Reflections");
        renderer_reflection_->render(scene, environment_, background_, static_cast<float>(time_));
    }
    render_views(view, scene, passes);

    reset_draw_calls();
    if (!select_fbos(image_width, image_height)) {
        renderer_text_->clear();
        profiler_->end_frame();
        return;
    }
    render_scene(view, scene, passes);
    const bool bloom = environment_.bloom > 0.0f && bloom_fbo_->resize(std::max(image_width / 2, 1), std::max(image_height / 2, 1));
    if (bloom) {
        const ProfilerScope scope(*profiler_, "Bloom");
        renderer_bloom_->render(*main_fbo_, *transparent_fbo_, *bloom_fbo_);
    }
    const bool smooth = antialiasing_ && final_fbo_->resize(image_width, image_height);
    {
        const ProfilerScope scope(*profiler_, "Tonemapping");
        renderer_tonemapping_->render(*main_fbo_, *transparent_fbo_, bloom ? bloom_fbo_.get() : nullptr, smooth ? *final_fbo_ : *window_fbo_);
    }
    if (smooth) {
        const ProfilerScope scope(*profiler_, "Antialiasing");
        renderer_antialiasing_->render(*final_fbo_, *window_fbo_);
    }
    {
        const ProfilerScope scope(*profiler_, "Text");
        if (controller && controller->show_frame_rate) {
            add_frame_rate();
        }
        if (controller && controller->show_profile) {
            add_profile();
        }
        renderer_text_->render(*window_fbo_);
    }
    profiler_->end_frame();

    statistics_.shadow_draw_calls     = renderer_shadow_->draw_calls();
    statistics_.depth_draw_calls      = renderer_depth_->draw_calls();
    statistics_.reflection_draw_calls = renderer_reflection_->draw_calls();
    statistics_.main_draw_calls       = main_draw_calls();
    GL_ERROR_CHECK();
}

void RendererMaster::render_views(const CameraView& camera, RenderScene& scene, const Passes& passes) {
    reset_draw_calls();
    const auto views = visible_views(scene, camera);
    if (!views.empty()) {
        const ProfilerScope scope(*profiler_, "Views");
        for (const RenderView& view : views) {
            ViewImages& images = *view.view->images();
            if (select_fbos(images.width(), images.height())) {
                render_scene(view.camera, scene, passes);
                renderer_view_tonemapping_->render(*main_fbo_, *transparent_fbo_, nullptr, images.next());
                images.swap();
            }
        }
    }
    statistics_.view_draw_calls = renderer_depth_->draw_calls() + main_draw_calls();
}

void RendererMaster::render_scene(const CameraView& camera, RenderScene& scene, const Passes& passes) {
    const Frustum frustum(camera.view_projection);
    scene.set_viewer(camera.position);
    frame_data_->upload(camera, scene, environment_, static_cast<float>(time_), passes.wireframe,
                        passes.ambient_occlusion ? ao_fbo_->attachment(GL_COLOR_ATTACHMENT0)->handle() : 0);
    frame_data_->bind();

    if (passes.ambient_occlusion) {
        {
            const ProfilerScope scope(*profiler_, "Depth and normals");
            renderer_depth_->render(scene, frustum, *normal_fbo_);
        }
        const ProfilerScope scope(*profiler_, "Ambient occlusion");
        renderer_ambient_occlusion_->render(*normal_fbo_, *ao_fbo_);
    }
    // Only models are drawn as wireframe. The passes that cover the whole image need filled triangles.
    {
        const ProfilerScope scope(*profiler_, "Opaque");
        GLState::set_wireframe(passes.wireframe);
        renderer_lit_->render(scene, frustum, background_, passes.ambient_occlusion, *main_fbo_);
        GLState::set_wireframe(false);
    }
    if (passes.sky) {
        const ProfilerScope scope(*profiler_, "Sky");
        renderer_sky_->render(*main_fbo_);
    }
    {
        const ProfilerScope scope(*profiler_, "Water");
        GLState::set_wireframe(passes.wireframe);
        renderer_water_->render(scene, frustum, *main_fbo_);
        GLState::set_wireframe(false);
    }
    if (environment_.light_shafts > 0.0f && environment_.fog_density > 0.0f) {
        const ProfilerScope scope(*profiler_, "Light shafts");
        renderer_light_shafts_->render(*main_fbo_);
    }
    if (!scene.flames.empty()) {
        const ProfilerScope scope(*profiler_, "Fire");
        renderer_fire_->render(scene, *main_fbo_);
    }
    if (!scene.jet_flames.empty() || !scene.particle_emitters.empty()) {
        const ProfilerScope scope(*profiler_, "Particles");
        renderer_jet_flame_->render(scene, *main_fbo_);
        renderer_particles_->render(scene, camera.position, *main_fbo_);
    }
    {
        const ProfilerScope scope(*profiler_, "Transparent");
        GLState::set_wireframe(passes.wireframe);
        renderer_transparent_->render(scene, frustum, *transparent_fbo_);
        GLState::set_wireframe(false);
    }
    // Holograms write depth that must not hide anything transparent. Shields bend everything else in the main image.
    {
        const ProfilerScope scope(*profiler_, "Holograms");
        GLState::set_wireframe(passes.wireframe);
        renderer_hologram_->render(scene, frustum, *main_fbo_);
        GLState::set_wireframe(false);
    }
    {
        const ProfilerScope scope(*profiler_, "Shields");
        GLState::set_wireframe(passes.wireframe);
        renderer_shield_->render(scene, frustum, *main_fbo_);
        GLState::set_wireframe(false);
    }
}

void RendererMaster::reset_draw_calls() {
    renderer_depth_->reset_draw_calls();
    renderer_lit_->reset_draw_calls();
    renderer_water_->reset_draw_calls();
    renderer_transparent_->reset_draw_calls();
    renderer_hologram_->reset_draw_calls();
    renderer_shield_->reset_draw_calls();
}

int RendererMaster::main_draw_calls() const {
    return renderer_lit_->draw_calls() + renderer_water_->draw_calls() + renderer_transparent_->draw_calls() + renderer_hologram_->draw_calls()
           + renderer_shield_->draw_calls();
}

void RendererMaster::create_fbos() {
    using Formats     = FBOData::Formats;
    normal_fbos_      = std::make_unique<FBOPool>(Formats {{GL_COLOR_ATTACHMENT0, GL_RGBA16F}});
    ao_fbos_          = std::make_unique<FBOPool>(Formats {{GL_COLOR_ATTACHMENT0, GL_R8}});
    main_fbos_        = std::make_unique<FBOPool>(Formats {{GL_COLOR_ATTACHMENT0, GL_RGBA16F}, {GL_DEPTH_ATTACHMENT, GL_DEPTH_COMPONENT32F}});
    transparent_fbos_ = std::make_unique<FBOPool>(Formats {{GL_COLOR_ATTACHMENT0, GL_RGBA16F}, {GL_COLOR_ATTACHMENT1, GL_R16F}});
    bloom_fbo_        = std::make_unique<FBOData>(Formats {{GL_COLOR_ATTACHMENT0, GL_R11F_G11F_B10F}});
    final_fbo_        = std::make_unique<FBOData>(Formats {{GL_COLOR_ATTACHMENT0, GL_RGBA8}});
    window_fbo_       = std::make_unique<WindowFBOData>();
}

bool RendererMaster::select_fbos(int width, int height) {
    normal_fbo_      = normal_fbos_->get(width, height);
    ao_fbo_          = ao_fbos_->get(width, height);
    main_fbo_        = main_fbos_->get(width, height);
    transparent_fbo_ = transparent_fbos_->get(width, height);
    if (!normal_fbo_ || !ao_fbo_ || !main_fbo_ || !transparent_fbo_) {
        return false;
    }
    normal_fbo_->share_attachment(GL_DEPTH_ATTACHMENT, *main_fbo_);
    transparent_fbo_->share_attachment(GL_DEPTH_ATTACHMENT, *main_fbo_);
    return normal_fbo_->resize(width, height) && transparent_fbo_->resize(width, height);    // checks them with the depth
}

void RendererMaster::add_profile() {
    Text text;
    text.content    = profiler_->entries().empty() ? " Measuring... " : profile_table(profiler_->entries());
    text.position   = Vec2f {12.0f, 40.0f};
    text.size       = 18.0f;
    text.background = Vec4f {0.0f, 0.0f, 0.0f, 0.6f};
    renderer_text_->add(text);
}

void RendererMaster::add_frame_rate() {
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
    renderer_text_->add(text);
}

bool RendererMaster::init_renderers(const std::filesystem::path& shader_directory) {
    profiler_                   = std::make_unique<Profiler>();
    renderer_shadow_            = std::make_unique<RendererShadow>(*profiler_);
    renderer_depth_             = std::make_unique<RendererDepth>(*profiler_);
    renderer_ambient_occlusion_ = std::make_unique<RendererAmbientOcclusion>(*profiler_);
    renderer_lit_               = std::make_unique<RendererLit>(*profiler_);
    renderer_reflection_        = std::make_unique<RendererReflection>(*profiler_, *renderer_lit_);
    renderer_sky_               = std::make_unique<RendererSky>();
    renderer_water_             = std::make_unique<RendererWater>(*profiler_);
    renderer_light_shafts_      = std::make_unique<RendererLightShafts>(*profiler_);
    particle_simulation_        = std::make_unique<ParticleSimulation>();
    renderer_jet_flame_         = std::make_unique<RendererJetFlame>(*profiler_);
    renderer_fire_              = std::make_unique<RendererFire>(*profiler_);
    renderer_particles_         = std::make_unique<RendererParticles>(*profiler_);
    renderer_transparent_       = std::make_unique<RendererTransparent>(*profiler_);
    renderer_hologram_          = std::make_unique<RendererHologram>(*profiler_);
    renderer_shield_            = std::make_unique<RendererShield>(*profiler_);
    renderer_bloom_             = std::make_unique<RendererBloom>();
    renderer_tonemapping_       = std::make_unique<RendererTonemapping>();
    renderer_view_tonemapping_  = std::make_unique<RendererTonemapping>();
    renderer_antialiasing_      = std::make_unique<RendererAntialiasing>();
    renderer_text_              = std::make_unique<RendererText>();
    return renderer_shadow_->init(shader_directory) && renderer_depth_->init(shader_directory) && renderer_ambient_occlusion_->init(shader_directory)
           && renderer_lit_->init(shader_directory) && renderer_reflection_->init(shader_directory) && renderer_sky_->init(shader_directory)
           && renderer_water_->init(shader_directory) && renderer_light_shafts_->init(shader_directory) && particle_simulation_->init(shader_directory)
           && renderer_jet_flame_->init(shader_directory) && renderer_fire_->init(shader_directory) && renderer_particles_->init(shader_directory) && renderer_transparent_->init(shader_directory)
           && renderer_hologram_->init(shader_directory) && renderer_shield_->init(shader_directory)
           && renderer_bloom_->init(shader_directory) && renderer_tonemapping_->init(shader_directory) && renderer_view_tonemapping_->init(shader_directory, true) && renderer_antialiasing_->init(shader_directory)
           && renderer_text_->init(shader_directory, std::filesystem::path(F3D_ASSET_DIRECTORY) / "fonts/dejavu_sans_mono.png");
}
