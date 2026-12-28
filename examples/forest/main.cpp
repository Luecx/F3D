#include "forest_scene.h"
#include "gldata/window_framebuffer.h"
#include "rendering/master_renderer.h"
#include "screenshot.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int WIDTH  = 1280;
constexpr int HEIGHT = 720;

/// Renders the view of the active camera without a visible window. Used to check the look and the speed of the scene.
int save_image(MasterRenderer& renderer, const std::string& file) {
    renderer.render_frame();
    if (!save_screenshot(file, WIDTH, HEIGHT)) {
        std::cerr << "Cannot write " << file << '\n';
        return 1;
    }
    constexpr int FRAMES = 40;
    const auto    start  = std::chrono::steady_clock::now();
    for (int i = 0; i < FRAMES; ++i) {
        renderer.render_frame();
        WindowFramebuffer::read_pixels(1, 1);    // waits for the GPU
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << seconds * 1000.0 / FRAMES << " ms per frame, " << renderer.statistics().depth_draw_calls << " + " << renderer.statistics().main_draw_calls << " + " << renderer.statistics().shadow_draw_calls << " draw calls\n";
    return 0;
}

}    // namespace

/// Usage: F3D_Forest [--screenshot file.ppm [x y z pitch yaw]] ...
int main(int argument_count, char** arguments) {
    const std::vector<std::string> options(arguments + 1, arguments + argument_count);
    const bool                     screenshot = !options.empty();

    WindowSettings                 settings;
    settings.width   = WIDTH;
    settings.height  = HEIGHT;
    settings.title   = "F3D Forest";
    settings.visible = !screenshot;
    settings.vsync   = !screenshot;

    MasterRenderer renderer;
    if (!renderer.initialize(settings)) {
        return 1;
    }
    renderer.set_antialiasing(true);

    ForestScene scene(renderer);
    scene.create();

    const Vec3f position {-1.0f, 1.7f, 12.0f};
    const Vec3f rotation {-4.0f, 0.0f, 0.0f};
    if (!screenshot) {
        scene.create_camera(position, rotation);
        renderer.run();
        return 0;
    }

    renderer.set_time(12.0);
    renderer.resources().finish_loading();
    int result = 0;
    for (std::size_t i = 0; i + 1 < options.size() && options[i] == "--screenshot";) {
        const std::string file       = options[i + 1];
        const bool        has_camera = i + 6 < options.size() && options[i + 2] != "--screenshot";
        const auto        number     = [&](std::size_t offset) { return std::strtof(options[i + offset].c_str(), nullptr); };
        if (has_camera) {
            scene.create_camera(Vec3f {number(2), number(3), number(4)}, Vec3f {number(5), number(6), 0.0f});
        } else {
            scene.create_camera(position, rotation);
        }
        result |= save_image(renderer, file);
        i += has_camera ? 7 : 2;
    }
    return result;
}
