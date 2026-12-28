#include "gl_error.h"

#include "../logging/logging.h"

#include <glad/glad.h>
#include <string>

namespace {

const char* error_name(GLenum error) {
    switch (error) {
        case GL_INVALID_ENUM: return "invalid enum";
        case GL_INVALID_VALUE: return "invalid value";
        case GL_INVALID_OPERATION: return "invalid operation";
        case GL_STACK_OVERFLOW: return "stack overflow";
        case GL_STACK_UNDERFLOW: return "stack underflow";
        case GL_OUT_OF_MEMORY: return "out of memory";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "invalid framebuffer operation";
        case GL_CONTEXT_LOST: return "context lost";
        default: return "unknown error";
    }
}

// A lost context reports errors forever, so never loop without a limit.
constexpr int MAX_REPORTED_ERRORS = 16;

}    // namespace

void gl_error_check(const char* function, const char* file, int line) {
    for (int i = 0; i < MAX_REPORTED_ERRORS; ++i) {
        const GLenum error = glGetError();
        if (error == GL_NO_ERROR) {
            return;
        }
        logging::log(logging::RENDER, logging::ERROR, std::string("OpenGL error in ") + function + " (" + file + ":" + std::to_string(line) + "): " + error_name(error));
    }
}
