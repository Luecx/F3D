#include "camera/camera_controller.h"
#include "gldata/window_framebuffer.h"
#include "race_scene.h"
#include "race_system.h"
#include "rendering/master_renderer.h"
#include "screenshot.h"
#include "track_check.h"
#include "track_layout.h"
#include "track_world.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int WIDTH  = 1280;
constexpr int HEIGHT = 720;

/// Prints the time per frame and the passes that need most of it.
void print_costs(MasterRenderer& renderer, RaceSystem& race, const std::string& name) {
    constexpr int REPEATS      = 40;
    const auto    set_measured = [&](bool measured) {
        for (auto& entity : renderer.ecs().each<CameraController>()) {
            entity.get<CameraController>()->show_profile = measured;
        }
    };
    set_measured(true);
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < REPEATS; ++i) {
        race.process(&renderer.ecs(), 0.0);    // moves the shadows like in the game
        renderer.render_frame();
        WindowFramebuffer::read_pixels(1, 1);    // waits for the GPU
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << name << ": " << seconds * 1000.0 / REPEATS << " ms per frame\n";
    for (const ProfileEntry& entry : renderer.profile()) {
        if (entry.gpu_milliseconds > 0.5) {
            std::cout << "    " << entry.name << ": " << entry.gpu_milliseconds << " ms, " << entry.draw_calls << " draw calls, " << entry.triangles << " triangles\n";
        }
    }
    set_measured(false);
}

/// Lets the autopilot drive without a visible window and saves an image at some times of the run.
/// @param options Pairs of a file and the seconds since the start of the countdown, in rising order.
int save_images(MasterRenderer& renderer, RaceSystem& race, const std::vector<std::string>& options) {
    constexpr double FRAME = 1.0 / 60.0;
    double           time  = 0.0;
    int              result = 0;
    renderer.resources().finish_loading();
    for (std::size_t i = 0; i + 1 < options.size(); i += 2) {
        const double until = std::strtod(options[i + 1].c_str(), nullptr);
        for (; time < until; time += FRAME) {
            race.advance(FRAME);
        }
        race.process(&renderer.ecs(), 0.0);
        renderer.set_time(time);
        renderer.render_frame();
        if (!save_screenshot(options[i], WIDTH, HEIGHT)) {
            std::cerr << "Cannot write " << options[i] << '\n';
            result = 1;
        }
        print_costs(renderer, race, options[i]);
    }
    return result;
}

}    // namespace

/// Usage: F3D_Race [--demo | --check | --screenshot file.ppm seconds [file.ppm seconds ...]]
int main(int argument_count, char** arguments) {
    std::vector<std::string> options(arguments + 1, arguments + argument_count);
    const std::string        mode      = options.empty() ? "" : options.front();
    const Track              track(create_track_layout());
    const Landscape          landscape = create_landscape(track);
    if (mode == "--check") {
        return check_track(track, landscape) ? 0 : 1;
    }
    const bool     screenshot = mode == "--screenshot";
    CollisionWorld world      = create_collision_world(track, landscape);

    WindowSettings settings;
    settings.width   = WIDTH;
    settings.height  = HEIGHT;
    settings.title   = "F3D Race";
    settings.visible = !screenshot;
    settings.vsync   = !screenshot;

    MasterRenderer renderer;
    if (!renderer.initialize(settings)) {
        return 1;
    }
    renderer.set_antialiasing(true);
    renderer.set_render_scale(0.85f);    // a high frame rate matters more here than the last detail, texts stay sharp

    RaceScene scene(renderer, track, landscape);
    scene.create();
    // initialize() has made the context of its window the current one.
    GLFWwindow* window = glfwGetCurrentContext();
    if (screenshot) {
        RaceSystem race(renderer, window, scene, track, world, landscape, true);
        options.erase(options.begin());
        return save_images(renderer, race, options);
    }
    renderer.ecs().create_system<RaceSystem>(renderer, window, scene, track, world, landscape, mode == "--demo");
    renderer.run();
    return 0;
}
