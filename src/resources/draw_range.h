#pragma once

#include <cstdint>

/** @brief Consecutive part of an index buffer. */
struct DrawRange {
    std::uint32_t first_index {0};
    std::uint32_t index_count {0};
};
