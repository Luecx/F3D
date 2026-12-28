#include "image_data.h"

#include <stdexcept>

void ImageData::load_to_gpu() {
    throw std::logic_error("an image has no GPU data, use a texture");
}
