#pragma once

#include "buffer_data.h"

/** @brief Shader storage buffer. Shaders read it through its binding point. */
class SSBOData : public BufferData {
    public:
    SSBOData()
        : BufferData(GL_SHADER_STORAGE_BUFFER) {}

    using BufferData::bind;
    void bind(GLuint binding_point) const;
};
