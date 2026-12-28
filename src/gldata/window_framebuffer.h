#pragma once

#include <cstdint>
#include <vector>

/** @brief The framebuffer that is shown in the window. Belongs to the context, not to the engine. */
class WindowFramebuffer {
    public:
    static void bind();

    /// Reads the image back as RGB, bottom row first. Waits for the GPU, so only use it for screenshots and tests.
    static std::vector<std::uint8_t> read_pixels(int width, int height);
};
