#pragma once

#include "fbo_data.h"

#include <cstdint>
#include <vector>

/**
 * @brief The framebuffer that is shown in the window.
 *
 * Belongs to the context and always has the id 0, so it is neither created nor deleted. It has no attachments, its
 * size is the one of the window.
 */
class WindowFBOData : public FBOData {
    public:
    WindowFBOData();

    /// Follows the size of the window. Takes the place of resize(), because the images belong to the window.
    using FBOData::set_size;

    /// Reads the image back as RGB, bottom row first. Waits for the GPU, so only use it for screenshots and tests.
    static std::vector<std::uint8_t> read_pixels(int width, int height);
};
