#include "screenshot.h"

#include "gldata/window_framebuffer.h"

#include <fstream>

bool save_screenshot(const std::string& file, int width, int height) {
    const auto    pixels = WindowFramebuffer::read_pixels(width, height);
    std::ofstream image(file, std::ios::binary);
    image << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y) {
        image.write(reinterpret_cast<const char*>(pixels.data()) + static_cast<std::streamoff>(y) * width * 3, width * 3);
    }
    return image.good();
}
