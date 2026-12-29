#include "texture_data.h"

#include "gl_error.h"

#include <algorithm>
#include <cassert>
#include <utility>

namespace {

GLuint create_texture(TextureType type) {
    GLuint id = 0;
    glCreateTextures(static_cast<GLenum>(type), 1, &id);
    return id;
}

void delete_texture(GLuint id) {
    glDeleteTextures(1, &id);
}

int mipmap_levels(const TextureSpecification& specification) {
    if (!specification.generate_mipmaps) {
        return 1;
    }
    int levels = 1;
    for (int size = std::max(specification.width, specification.height); size > 1; size /= 2) {
        ++levels;
    }
    return levels;
}

}    // namespace

TextureData::TextureData(const TextureSpecification& specification, const void* pixels)
    : GLData(create_texture(specification.type), delete_texture)
    , specification_(specification) {
    assert(!pixels || specification.type == TextureType::TEX_2D);

    glTextureStorage2D(id(), mipmap_levels(specification), specification.internal_format, specification.width, specification.height);
    glTextureParameteri(id(), GL_TEXTURE_MIN_FILTER, specification.min_filter);
    glTextureParameteri(id(), GL_TEXTURE_MAG_FILTER, specification.mag_filter);
    glTextureParameteri(id(), GL_TEXTURE_WRAP_S, specification.wrap);
    glTextureParameteri(id(), GL_TEXTURE_WRAP_T, specification.wrap);
    glTextureParameteri(id(), GL_TEXTURE_WRAP_R, specification.wrap);
    if (specification.max_anisotropy > 1.0f) {
        glTextureParameterf(id(), GL_TEXTURE_MAX_ANISOTROPY, specification.max_anisotropy);    // the driver limits it itself
    }

    if (specification.data_format == GL_RED) {
        // Greyscale images should read as grey, not as red.
        const GLint swizzle[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
        glTextureParameteriv(id(), GL_TEXTURE_SWIZZLE_RGBA, swizzle);
    }

    if (pixels) {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);    // rows of RGB images are not aligned to 4 bytes
        glTextureSubImage2D(id(), 0, 0, 0, specification.width, specification.height, specification.data_format, specification.data_type, pixels);
        if (specification.generate_mipmaps) {
            glGenerateTextureMipmap(id());
        }
    }
    GL_ERROR_CHECK();
}

TextureData::~TextureData() {
    if (handle_ != 0) {
        glMakeTextureHandleNonResidentARB(handle_);
    }
}

TextureData::TextureData(TextureData&& other) noexcept
    : GLData(std::move(other))
    , specification_(other.specification_)
    , handle_(std::exchange(other.handle_, 0)) {}

TextureData& TextureData::operator=(TextureData&& other) noexcept {
    GLData::operator=(std::move(other));
    std::swap(specification_, other.specification_);
    std::swap(handle_, other.handle_);
    return *this;
}

void TextureData::bind() const {
    glBindTexture(static_cast<GLenum>(specification_.type), id());
}

void TextureData::unbind() const {
    glBindTexture(static_cast<GLenum>(specification_.type), 0);
}

void TextureData::update_mipmaps() const {
    glGenerateTextureMipmap(id());
}

std::uint64_t TextureData::handle() const {
    if (handle_ == 0 && valid()) {
        handle_ = glGetTextureHandleARB(id());
        glMakeTextureHandleResidentARB(handle_);
        GL_ERROR_CHECK();
    }
    return handle_;
}
