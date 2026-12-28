#pragma once

#include "buffer_data.h"

/** @brief Buffer with 32 bit indices. VAOData uses it for indexed draws. */
class IndexBufferData : public BufferData {
    public:
    IndexBufferData()
        : BufferData(GL_ELEMENT_ARRAY_BUFFER) {}
};
