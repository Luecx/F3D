#pragma once

#include "math/mat.h"
#include "resources/mesh_geometry.h"

// Simple shapes with round edges and the material slot "Block". The uv coordinates are lengths in meters, so the lines of the test
// texture have the same size on every shape. The origin is the corner with the smallest coordinates.

MeshGeometry create_block(const Vec3f& size);

/// Rises towards positive x. Below the slope lies a block with the height @p base.
MeshGeometry create_ramp(float length, float rise, float width, float base);

/// Steps that rise towards positive x, each as long as it is high.
MeshGeometry create_stairs(int steps, float step_size, float width, float base);

/// A block with a round opening along z. @p side is the width of the two feet.
MeshGeometry create_arch(const Vec3f& size, float side);

/// A round column along the z axis. The origin is the center of its end.
MeshGeometry create_column(float height);

/// The bell of an engine. It opens along z up to the origin, the center of the opening with the given radius.
MeshGeometry create_nozzle(float length, float radius);

/// Between a cube and a ball: a soft body with its center at the origin. Its surface has very light, wide bumps
/// like sheet metal. They are part of the mesh, because the 8 bits of a normal map are too coarse for a mirror.
MeshGeometry create_body(const Vec3f& size);

/// A flat rectangle that shows an image. It has the material slot "Image", faces along z and has its center at the origin.
MeshGeometry create_panel(const Vec2f& size);

/// Calm water at height 0 around the origin with the material slot "Water", 8 km wide. Its cells get larger with the distance, but
/// neighbours always share whole edges, as an OceanMaterial needs it.
MeshGeometry create_sea();

/// A burnt log along z with its axis at the origin, uneven and slightly bent. The texture covers it once.
MeshGeometry create_log(float length, float radius, int seed);

/// A wooden crate that stands on the origin: boards in a frame with a diagonal beam on each side.
MeshGeometry create_crate(float size);

/// A rounded stone around the origin, roughly as large as a ball with the radius 1.
MeshGeometry create_stone(int seed);
