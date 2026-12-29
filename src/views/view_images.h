#pragma once

#include "../gldata/fbo_data.h"

#include <array>
#include <cstddef>

/**
 * @brief Two images that take turns: one is shown while the next one is drawn.
 *
 * A shader must not read the image it draws to. So a surface that appears in its own image shows the last one there.
 */
class ViewImages {
    public:
    /// Both images are black.
    ViewImages(int width, int height);

    /// The last finished image. Linear colors, may be brighter than 1.
    const TextureData& finished() const {
        return *framebuffers_[1 - next_].attachment(GL_COLOR_ATTACHMENT0);
    }

    /// The framebuffer of the next image.
    FBOData& next() {
        return framebuffers_[next_];
    }

    /// Shows the next image from now on.
    void swap();

    int  width() const {
        return framebuffers_[0].width();
    }
    int height() const {
        return framebuffers_[0].height();
    }

    private:
    std::array<FBOData, 2> framebuffers_;
    std::size_t            next_ {0};
};
