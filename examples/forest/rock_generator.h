#pragma once

#include "resources/mesh_geometry.h"

#include <cstdint>

/// A rock with flat broken faces and a radius of about 1 around the origin, slot "Ground".
/// @param subdivisions Every step has four times as many triangles.
MeshGeometry create_rock(std::uint32_t seed, int subdivisions);
