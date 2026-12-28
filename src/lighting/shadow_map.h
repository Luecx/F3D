#pragma once

#include "../gldata/fbo_data.h"
#include "../gldata/texture_type.h"

#include <cstdint>
#include <memory>

/** @brief Depth texture as seen from a light. A cube map has six faces, a 2D texture only face 0. */
class ShadowMap {
    public:
    ShadowMap(TextureType type, int resolution);

    /// Creates, replaces or frees the shadow map of a light so that it matches the settings.
    static void update(std::unique_ptr<ShadowMap>& shadow_map, bool casts_shadows, TextureType type, int resolution);

    /// Clears a face and directs the following draw calls to it.
    void begin(int face);

    int  face_count() const {
        return type_ == TextureType::TEX_CUBE_MAP ? 6 : 1;
    }
    int resolution() const {
        return resolution_;
    }
    std::uint64_t handle() const;

    /// Distance between two pixels in texture coordinates.
    float texel_size() const {
        return 1.0f / static_cast<float>(resolution_);
    }

    private:
    TextureType type_;
    int         resolution_;
    FBOData     framebuffer_;
};
