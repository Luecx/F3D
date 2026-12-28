#pragma once

#include "resources/mesh_geometry.h"
#include "river_valley.h"

/// The ground of a square part of the valley, slot "Ground".
/// @param spacing Distance between two vertices. The border hangs down a little to hide gaps to coarser neighbours.
MeshGeometry create_ground(const RiverValley& valley, float min_x, float min_z, float size, float spacing);

/// The surface of the river, slot "Water". uv is the position across and along the river.
MeshGeometry create_water(const RiverValley& valley);
