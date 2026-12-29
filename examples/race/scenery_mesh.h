#pragma once

#include "landscape.h"
#include "resources/mesh_geometry.h"

/// Arch over the road with a sign. The origin is on the road. Slots: Post, Banner
MeshGeometry create_gate();

/// Pillar with a square base area of 1 between the heights 0 and 1, slot "Concrete".
MeshGeometry create_pillar();

/// Board with arrows for the outside of a curve. Seen from the front they point to the left. Slots: Post, Sign
MeshGeometry create_curve_sign(bool to_the_left);

/// Rows of seats with people. The front faces the negative z axis. Slots: Concrete, SeatsA, SeatsB, SeatsC, Skin, Post, Roof
MeshGeometry create_grandstand();

/// A square part of the landscape, slot "Ground".
MeshGeometry create_landscape_tile(const Landscape& landscape, float min_x, float min_z, float size, float spacing);
