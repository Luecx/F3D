#pragma once

#include "../math/mat.h"

/** @brief One placement of a model in the scene. */
struct Instance {
    Mat4f transform = Mat4f::eye();
    Vec4f custom {0.0f, 0.0f, 0.0f, 0.0f};    ///< Free data, its meaning is defined by the shader.
    bool  visible = true;                     ///< Stays on the CPU. Invisible instances are not uploaded.
};
