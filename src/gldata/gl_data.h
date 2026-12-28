#pragma once

#include <glad/glad.h>

/**
 * @brief Base class of all OpenGL objects. Owns exactly one handle.
 *
 * The derived class creates the handle and names the function that deletes it. The base class then
 * takes care of the lifetime: the handle is deleted in the destructor, can be moved, but not copied.
 * All objects must be created and destroyed on the render thread.
 */
class GLData {
    public:
    using Deleter = void (*)(GLuint id);

    virtual ~GLData();

    GLData(const GLData&)            = delete;
    GLData& operator=(const GLData&) = delete;

    /// The underlying handle, 0 after the object has been moved from.
    GLuint id() const {
        return id_;
    }
    bool valid() const {
        return id_ != 0;
    }

    virtual void bind() const   = 0;
    virtual void unbind() const = 0;

    protected:
    GLData(GLuint id, Deleter deleter);
    GLData(GLData&& other) noexcept;
    GLData& operator=(GLData&& other) noexcept;

    private:
    GLuint  id_;
    Deleter deleter_;
};
