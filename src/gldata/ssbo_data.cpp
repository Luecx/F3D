#include "ssbo_data.h"

void SSBOData::bind(GLuint binding_point) const {
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding_point, id());
}
