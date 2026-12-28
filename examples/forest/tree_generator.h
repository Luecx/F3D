#pragma once

#include "resources/mesh_geometry.h"

#include <cstdint>

/** @brief What a broad-leaved tree looks like. Lengths are in metres. */
struct BroadleafShape {
    float height {13.0f};
    float trunk_radius {0.26f};
    float crown_start {0.32f};     ///< Height of the lowest branch relative to the tree.
    float branch_length {4.2f};    ///< Of the longest branch.
    float branch_angle {55.0f};    ///< Between trunk and branch in degrees.
    float droop {0.0f};            ///< How far the ends of the branches hang down.
    int   branches {17};
    float leaf_size {1.5f};        ///< Side length of a spray of leaves.
    int   leaves_per_branch {9};
};

/** @brief What a spruce looks like. Lengths are in metres. */
struct SpruceShape {
    float height {19.0f};
    float trunk_radius {0.27f};
    float crown_start {0.10f};
    float branch_length {3.1f};
    int   whorls {25};
    int   branches_per_whorl {7};
};

/// Trees with the slots "Bark" and "Leaves". The trunk stands at the origin.
/// @param detail 1 is for trees close to the camera, smaller values give fewer and larger leaves for distant ones.
MeshGeometry create_broadleaf(const BroadleafShape& shape, std::uint32_t seed, float detail);
MeshGeometry create_spruce(const SpruceShape& shape, std::uint32_t seed, float detail);
