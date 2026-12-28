#pragma once

#include <cstdint>
#include <string>
#include <vector>

/** @brief Decoded image with 8 bit per channel. The first row is the bottom row, as OpenGL expects it. */
class ImageBuffer {
    public:
    /// Reads and decodes an image file. Throws if that fails.
    explicit ImageBuffer(const std::string& file);

    int width() const {
        return width_;
    }
    int height() const {
        return height_;
    }
    int channels() const {
        return channels_;
    }
    const std::uint8_t* pixels() const {
        return pixels_.data();
    }

    private:
    int                       width_ {0};
    int                       height_ {0};
    int                       channels_ {0};
    std::vector<std::uint8_t> pixels_;
};
