#include "image_buffer.h"

#include <memory>
#include <stdexcept>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

ImageBuffer::ImageBuffer(const std::string& file) {
    stbi_set_flip_vertically_on_load_thread(1);
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> data(stbi_load(file.c_str(), &width_, &height_, &channels_, 0), stbi_image_free);
    if (!data) {
        throw std::runtime_error("cannot read image " + file + ": " + stbi_failure_reason());
    }
    const auto size = static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_) * static_cast<std::size_t>(channels_);
    pixels_.assign(data.get(), data.get() + size);
}
