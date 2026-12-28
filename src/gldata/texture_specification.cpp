#include "texture_specification.h"

TextureSpecification TextureSpecification::render_target(TextureType type, int width, int height, GLenum internal_format) {
    TextureSpecification specification;
    specification.type             = type;
    specification.width            = width;
    specification.height           = height;
    specification.internal_format  = internal_format;
    specification.min_filter       = GL_LINEAR;
    specification.wrap             = GL_CLAMP_TO_EDGE;
    specification.generate_mipmaps = false;
    specification.max_anisotropy   = 1.0f;
    return specification;
}
