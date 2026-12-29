#include "fbo_pool.h"

#include <algorithm>

FBOData* FBOPool::get(int width, int height) {
    const auto existing = std::find_if(framebuffers_.begin(), framebuffers_.end(), [&](const auto& framebuffer) {
        return framebuffer->width() == width && framebuffer->height() == height;
    });
    if (existing != framebuffers_.end()) {
        std::rotate(existing, existing + 1, framebuffers_.end());
        return framebuffers_.back().get();
    }
    auto framebuffer = std::make_unique<FBOData>(formats_);
    if (!framebuffer->resize(width, height)) {
        return nullptr;
    }
    if (framebuffers_.size() == MAX_SIZES) {
        framebuffers_.erase(framebuffers_.begin());
    }
    framebuffers_.push_back(std::move(framebuffer));
    return framebuffers_.back().get();
}
