#pragma once

#include "../gldata/fbo_data.h"

#include <array>
#include <cstddef>
#include <cstdint>

/**
 * @brief Cube map with everything around a point, which surfaces mirror.
 *
 * The smaller mipmaps are more and more blurred. Rough surfaces read those.
 */
class ReflectionMap {
    public:
    static constexpr int FACE_COUNT = 6;

    explicit ReflectionMap(int resolution);

    /// What the renderer has drawn into a face, see set_content(). 0 is nothing.
    std::uint64_t content(int face) const {
        return content_[static_cast<std::size_t>(face)];
    }

    /// Remembers a number that describes the content, so that unchanged surroundings are not drawn again.
    void set_content(int face, std::uint64_t content) {
        content_[static_cast<std::size_t>(face)] = content;
    }

    /// Whether all faces have been drawn.
    bool     complete() const;

    /// The framebuffer that draws into a face.
    FBOData& face(int face);

    /// Brings the mipmaps up to date after faces have changed.
    void               update_mipmaps();

    const TextureData& texture() const {
        return *framebuffer_.attachment(GL_COLOR_ATTACHMENT0);
    }
    int resolution() const {
        return framebuffer_.width();
    }

    private:
    FBOData                               framebuffer_;
    std::array<std::uint64_t, FACE_COUNT> content_ {};
};
