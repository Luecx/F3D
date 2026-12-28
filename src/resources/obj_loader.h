#pragma once

#include "mesh_geometry.h"

#include <string>

/**
 * @brief Reads OBJ files.
 *
 * Every material becomes a slot. Polygons are split into triangles. Normals are only computed for vertices
 * that have none in the file.
 */
class ObjLoader {
    public:
    /// Throws if the file cannot be read or contains no valid triangles.
    MeshGeometry load(const std::string& file) const;
};
