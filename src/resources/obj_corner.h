#pragma once

#include <tuple>

/** @brief Corner of a face in an OBJ file. Indices start at 0, -1 means that the value is missing. */
struct ObjCorner {
    int  position {-1};
    int  uv {-1};
    int  normal {-1};
    int  slot {0};    ///< Vertices are never shared between slots.

    bool operator<(const ObjCorner& other) const {
        return std::tie(position, uv, normal, slot) < std::tie(other.position, other.uv, other.normal, other.slot);
    }
};
