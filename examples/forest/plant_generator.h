#pragma once

#include "resources/mesh_geometry.h"

#include <cstdint>

// Small plants with the slot "Leaves". They stand at the origin.

/// A tuft of grass. @p height is the length of the longest blades, @p radius the size of the tuft on the ground.
MeshGeometry create_grass(std::uint32_t seed, int blades, float height, float radius, float blade_width);

/// Several fronds around a common root.
MeshGeometry create_fern(std::uint32_t seed, int fronds, float length);

/// A bush of leaf sprays without a visible trunk.
MeshGeometry create_bush(std::uint32_t seed, int sprays, float size);

/// Flowers with thin stems, slots "Leaves" and "Petals".
MeshGeometry create_flowers(std::uint32_t seed, int count, float height, float radius);
