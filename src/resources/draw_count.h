#pragma once

#include <cstdint>

/** @brief How much has been drawn. */
struct DrawCount {
    int           draw_calls {0};
    std::uint64_t triangles {0};    ///< Of all instances together.

    DrawCount&    operator+=(const DrawCount& other) {
        draw_calls += other.draw_calls;
        triangles += other.triangles;
        return *this;
    }
};
