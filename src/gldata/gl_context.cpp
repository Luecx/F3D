#include "gl_context.h"

#include "../logging/logging.h"

#include <glad/glad.h>
#include <string>

namespace {

std::string gl_string(GLenum name) {
    const auto* text = reinterpret_cast<const char*>(glGetString(name));
    return text ? text : "unknown";
}

}    // namespace

bool GLContext::load(ProcLoader loader) {
    if (!gladLoadGLLoader(loader)) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to load the OpenGL functions");
        return false;
    }

    logging::log(logging::RENDER, logging::INFO, "OpenGL " + gl_string(GL_VERSION) + " on " + gl_string(GL_RENDERER));

    if (!GLAD_GL_VERSION_4_6) {
        logging::log(logging::RENDER, logging::ERROR, "OpenGL 4.6 is required, found " + gl_string(GL_VERSION));
        return false;
    }
    if (!GLAD_GL_ARB_bindless_texture) {
        logging::log(logging::RENDER, logging::ERROR, "GL_ARB_bindless_texture is required but not supported by " + gl_string(GL_RENDERER));
        return false;
    }
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);    // no visible edges between the faces
    return true;
}
