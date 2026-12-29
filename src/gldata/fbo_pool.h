#pragma once

#include "fbo_data.h"

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

/**
 * @brief Framebuffers with the same formats in different sizes.
 *
 * One frame draws images of several sizes, for example the window and a display inside the scene. Creating the
 * framebuffers again for each of them would be slow. The sizes that were not used for the longest time are freed.
 */
class FBOPool {
    public:
    explicit FBOPool(FBOData::Formats formats)
        : formats_(std::move(formats)) {}

    /// The framebuffer with this size. Valid until get() was called for other sizes.
    /// Returns nullptr if it cannot be created. Attachments that are not in the formats have to be shared before it is used.
    FBOData* get(int width, int height);

    private:
    static constexpr std::size_t MAX_SIZES = 4;

    FBOData::Formats                      formats_;
    std::vector<std::unique_ptr<FBOData>> framebuffers_;    ///< The one that was used last is at the end.
};
