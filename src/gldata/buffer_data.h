#pragma once

#include "gl_data.h"

#include <vector>

/** @brief Base class of all buffers. Knows its target and uploads bytes. */
class BufferData : public GLData {
    public:
    void bind() const override;
    void unbind() const override;

    /// Replaces the whole content. The storage only grows, so frequent uploads do not reallocate it.
    void set_data(const void* data, GLsizeiptr size, GLenum usage = GL_STATIC_DRAW);

    template<typename T>
    void set_data(const std::vector<T>& data, GLenum usage = GL_STATIC_DRAW) {
        set_data(data.data(), static_cast<GLsizeiptr>(data.size() * sizeof(T)), usage);
    }

    /// Overwrites a part of the existing content.
    void       update_data(GLintptr offset, const void* data, GLsizeiptr size);

    GLsizeiptr capacity() const {
        return capacity_;
    }

    protected:
    explicit BufferData(GLenum target);

    private:
    GLenum     target_;
    GLsizeiptr capacity_ {0};
};
