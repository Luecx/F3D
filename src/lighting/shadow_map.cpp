#include "shadow_map.h"

#include "../gldata/gl_state.h"

#include <algorithm>

ShadowMap::ShadowMap(TextureType type, int resolution)
    : type_(type)
    , resolution_(resolution) {
    framebuffer_.attach(GL_DEPTH_ATTACHMENT, std::make_shared<TextureData>(TextureSpecification::render_target(type, resolution, resolution, GL_DEPTH_COMPONENT32F)));
}

void ShadowMap::update(std::unique_ptr<ShadowMap>& shadow_map, bool casts_shadows, TextureType type, int resolution) {
    resolution = std::max(resolution, 1);
    if (!casts_shadows) {
        shadow_map.reset();
    } else if (!shadow_map || shadow_map->resolution() != resolution) {
        shadow_map = std::make_unique<ShadowMap>(type, resolution);
    }
}

void ShadowMap::begin(int face) {
    if (type_ == TextureType::TEX_CUBE_MAP) {
        framebuffer_.select_cube_face(GL_DEPTH_ATTACHMENT, face);
    }
    framebuffer_.bind();
    framebuffer_.clear_depth();
    GLState::set_viewport(resolution_, resolution_);
}

std::uint64_t ShadowMap::handle() const {
    return framebuffer_.attachment(GL_DEPTH_ATTACHMENT)->handle();
}
