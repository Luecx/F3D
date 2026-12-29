#pragma once

#include "../math/mat.h"

#include <cstddef>
#include <cstdint>

/** @brief One character on the screen. Mirrors `Glyph` in text.vert (std430). */
struct GpuGlyph {
    Vec4f         color;
    Vec2f         position;
    float         size;
    std::uint32_t character;    ///< Index in the font image. 0 is the space and fills its whole area.
};

static_assert(sizeof(GpuGlyph) == 32);
static_assert(offsetof(GpuGlyph, position) == 16);
static_assert(offsetof(GpuGlyph, size) == 24);
static_assert(offsetof(GpuGlyph, character) == 28);
