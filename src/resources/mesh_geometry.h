#pragma once

#include "../math/mat.h"

#include <cstdint>
#include <string>
#include <vector>

/** @brief Triangles in RAM. Every vertex belongs to one material slot. */
struct MeshGeometry {
    std::vector<Vec3f>         positions;
    std::vector<Vec3f>         normals;
    std::vector<Vec2f>         uvs;
    std::vector<std::uint32_t> slots;    ///< Material slot of each vertex.

    /// How much light from the surroundings reaches each vertex, 0 to 1. Empty means 1 everywhere.
    std::vector<float> occlusion;

    /// Vertex indices of the triangles, one list per slot.
    std::vector<std::vector<std::uint32_t>> slot_indices;

    /// Material name of each slot. Empty for triangles without a material.
    std::vector<std::string> slot_names;

    /// Paths of the material files, in the order in which they are searched.
    std::vector<std::string> material_files;
};
