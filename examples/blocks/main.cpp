#include "block_scene.h"
#include "rendering/renderer_master.h"
#include "screenshot.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

/// Usage: F3D_Blocks [--screenshot file.ppm [x y z pitch yaw]]
int main(int argument_count, char** arguments) {
    constexpr int                  WIDTH  = 1280;
    constexpr int                  HEIGHT = 720;
    const std::vector<std::string> options(arguments + 1, arguments + argument_count);
    const bool                     screenshot = options.size() >= 2 && options[0] == "--screenshot";

    WindowSettings                 settings;
    settings.width   = WIDTH;
    settings.height  = HEIGHT;
    settings.title   = "F3D Blocks";
    settings.visible = !screenshot;

    RendererMaster renderer;
    if (!renderer.initialize(settings)) {
        return 1;
    }
    renderer.set_antialiasing(true);

    BlockScene scene(renderer);
    scene.create();

    Vec3f position {-7.0f, 13.0f, 25.0f};
    Vec3f rotation {-17.0f, -14.0f, 0.0f};
    if (screenshot && options.size() >= 7) {
        const auto number = [&](std::size_t index) { return std::strtof(options[index].c_str(), nullptr); };
        position          = Vec3f {number(2), number(3), number(4)};
        rotation          = Vec3f {number(5), number(6), 0.0f};
    }
    scene.create_camera(position, rotation);
    if (!screenshot) {
        renderer.run();
        return 0;
    }

    renderer.resources().finish_loading();
    renderer.set_time(4.0);
    renderer.render_frame();    // the particles start here and have some seconds to spread
    renderer.set_time(12.0);
    for (int i = 0; i < 12; ++i) {
        renderer.render_frame();    // every frame adds a level to a display that sees itself
    }
    if (!save_screenshot(options[1], WIDTH, HEIGHT)) {
        std::cerr << "Cannot write " << options[1] << '\n';
        return 1;
    }
    return 0;
}
