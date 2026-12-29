#include "reflection_map.h"

#include <algorithm>
#include <memory>

ReflectionMap::ReflectionMap(int resolution) {
    auto color             = TextureSpecification::render_target(TextureType::TEX_CUBE_MAP, resolution, resolution, GL_RGBA16F);
    color.generate_mipmaps = true;
    color.min_filter       = GL_LINEAR_MIPMAP_LINEAR;
    framebuffer_.attach(GL_COLOR_ATTACHMENT0, std::make_shared<TextureData>(color));
    framebuffer_.attach(GL_DEPTH_ATTACHMENT, std::make_shared<TextureData>(TextureSpecification::render_target(TextureType::TEX_2D, resolution, resolution, GL_DEPTH_COMPONENT32F)));
}

bool ReflectionMap::complete() const {
    return std::none_of(content_.begin(), content_.end(), [](std::uint64_t content) { return content == 0; });
}

FBOData& ReflectionMap::face(int face) {
    framebuffer_.select_cube_face(GL_COLOR_ATTACHMENT0, face);
    return framebuffer_;
}

void ReflectionMap::update_mipmaps() {
    texture().update_mipmaps();
}
