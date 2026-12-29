#include "view.h"

#include <algorithm>

void View::update() {
    const int image_width  = std::max(width, 1);
    const int image_height = std::max(height, 1);
    if (!images_ || images_->width() != image_width || images_->height() != image_height) {
        images_ = std::make_unique<ViewImages>(image_width, image_height);
    }
}
