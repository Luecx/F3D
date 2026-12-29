#pragma once

#include "gl_data.h"
#include "texture_specification.h"

#include <cstdint>
#include <memory>

/**
 * @brief 2D or cube map texture.
 *
 * Size, format and sampling are fixed in the constructor. OpenGL forbids changing them once a bindless
 * handle exists, so a new size always means a new TextureData.
 */
class TextureData : public GLData {
    public:
    using SPtr = std::shared_ptr<TextureData>;

    /// Creates the texture. A 2D texture can be filled with @p pixels, tightly packed rows.
    explicit TextureData(const TextureSpecification& specification, const void* pixels = nullptr);
    ~TextureData() override;

    TextureData(TextureData&& other) noexcept;
    TextureData& operator=(TextureData&& other) noexcept;

    void         bind() const override;
    void         unbind() const override;

    /// The bindless handle for shaders. Created and made resident on first use.
    std::uint64_t               handle() const;

    /// Computes the smaller levels from the largest one after something was drawn into it.
    void                        update_mipmaps() const;

    const TextureSpecification& specification() const {
        return specification_;
    }

    private:
    TextureSpecification  specification_;
    mutable std::uint64_t handle_ {0};
};
