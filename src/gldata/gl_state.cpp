#include "gl_state.h"

#include <glad/glad.h>

namespace {

void set_enabled(GLenum capability, bool enabled) {
    if (enabled) {
        glEnable(capability);
    } else {
        glDisable(capability);
    }
}

}    // namespace

void GLState::set_depth_test(bool enabled) {
    set_enabled(GL_DEPTH_TEST, enabled);
}

void GLState::set_depth_write(bool enabled) {
    glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}

void GLState::set_face_culling(bool enabled) {
    set_enabled(GL_CULL_FACE, enabled);
    glCullFace(GL_BACK);
}

void GLState::enable_oit_blending() {
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunci(0, GL_ONE, GL_ONE);
    glBlendFunci(1, GL_ZERO, GL_ONE_MINUS_SRC_COLOR);
}

void GLState::disable_blending() {
    glDisable(GL_BLEND);
}

void GLState::set_viewport(int width, int height) {
    glViewport(0, 0, width, height);
}
