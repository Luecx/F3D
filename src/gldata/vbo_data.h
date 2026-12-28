#pragma once

#include "buffer_data.h"

/** @brief Vertex buffer. VAOData connects it to a shader attribute. */
class VBOData : public BufferData {
    public:
    VBOData()
        : BufferData(GL_ARRAY_BUFFER) {}
};
