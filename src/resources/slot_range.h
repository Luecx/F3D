#pragma once

#include "draw_range.h"

#include <cstdint>

/** @brief The triangles of one material slot in the index buffer. */
struct SlotRange {
    std::uint32_t slot {0};
    DrawRange     range;
};
