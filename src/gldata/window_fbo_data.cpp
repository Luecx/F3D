#include "window_fbo_data.h"

WindowFBOData::WindowFBOData()
    : FBOData(0, nullptr) {}    // GLData never deletes the id 0

std::vector<std::uint8_t> WindowFBOData::read_pixels(int width, int height) {
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    return pixels;
}
