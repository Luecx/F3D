#include "buffer_data.h"

#include "gl_error.h"

#include <cassert>

namespace {

GLuint create_buffer() {
    GLuint id = 0;
    glCreateBuffers(1, &id);
    return id;
}

void delete_buffer(GLuint id) {
    glDeleteBuffers(1, &id);
}

}    // namespace

BufferData::BufferData(GLenum target)
    : GLData(create_buffer(), delete_buffer)
    , target_(target) {}

void BufferData::bind() const {
    glBindBuffer(target_, id());
}

void BufferData::unbind() const {
    glBindBuffer(target_, 0);
}

void BufferData::set_data(const void* data, GLsizeiptr size, GLenum usage) {
    if (size > capacity_) {
        glNamedBufferData(id(), size, data, usage);
        capacity_ = size;
    } else if (size > 0) {
        // Orphan the old storage: the GPU may still read it for the previous frame.
        glInvalidateBufferData(id());
        glNamedBufferSubData(id(), 0, size, data);
    }
    GL_ERROR_CHECK();
}

void BufferData::update_data(GLintptr offset, const void* data, GLsizeiptr size) {
    assert(offset + size <= capacity_);
    glNamedBufferSubData(id(), offset, size, data);
    GL_ERROR_CHECK();
}
