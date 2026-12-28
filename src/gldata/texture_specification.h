#pragma once

#include "texture_type.h"

/** @brief Size, format and sampling of a texture. Fixed once the texture exists. */
struct TextureSpecification {
    TextureType type             = TextureType::TEX_2D;
    int         width            = 1;
    int         height           = 1;

    GLenum      internal_format  = GL_RGBA8;
    GLenum      data_format      = GL_RGBA;
    GLenum      data_type        = GL_UNSIGNED_BYTE;

    GLint       min_filter       = GL_LINEAR_MIPMAP_LINEAR;
    GLint       mag_filter       = GL_LINEAR;
    GLint       wrap             = GL_REPEAT;

    bool        generate_mipmaps = true;

    /// Keeps textures sharp that are seen from a flat angle. 1 turns it off.
    float       max_anisotropy   = 8.0f;

    /// Describes a render target or shadow map: no mipmaps, clamped to the edge.
    static TextureSpecification render_target(TextureType type, int width, int height, GLenum internal_format);
};
