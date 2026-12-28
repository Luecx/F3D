#pragma once

#include "../math/mat.h"

#include <cstddef>

/** @brief One element of the instance buffer. Mirrors `Instance` in instance.glsl (std430, row_major). */
struct GpuInstance {
    Mat4f transform;
    Vec4f custom;
};

static_assert(sizeof(GpuInstance) == 80);
static_assert(offsetof(GpuInstance, custom) == 64);
