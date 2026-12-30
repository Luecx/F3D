#pragma once

#include "../gldata/fbo_data.h"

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

    /// Whether all faces have been drawn.
    bool complete() const {
        return drawn_faces_ >= FACE_COUNT;
    }

    /// The face whose turn it is.
    int next_face() const {
        return static_cast<int>(drawn_faces_ % FACE_COUNT);
    }

    /// The framebuffer that draws into next_face(). Afterwards it is the turn of the following one.
    FBOData&           select_next_face();

    /// Brings the mipmaps up to date after faces have changed.
    void               update_mipmaps();

    const TextureData& texture() const {
        return *framebuffer_.attachment(GL_COLOR_ATTACHMENT0);
    }
    int resolution() const {
        return framebuffer_.width();
    }

    private:
    FBOData       framebuffer_;
    std::uint64_t drawn_faces_ {0};    ///< Since the beginning
};
