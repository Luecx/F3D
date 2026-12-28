#include "gl_data.h"

#include <utility>

GLData::GLData(GLuint id, Deleter deleter)
    : id_(id)
    , deleter_(deleter) {}

GLData::~GLData() {
    if (id_ != 0) {
        deleter_(id_);
    }
}

GLData::GLData(GLData&& other) noexcept
    : id_(std::exchange(other.id_, 0))
    , deleter_(other.deleter_) {}

GLData& GLData::operator=(GLData&& other) noexcept {
    // The old handle moves to other and is deleted together with it.
    std::swap(id_, other.id_);
    std::swap(deleter_, other.deleter_);
    return *this;
}
