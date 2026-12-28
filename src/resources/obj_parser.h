#pragma once

#include "../math/mat.h"
#include "mesh_geometry.h"
#include "obj_corner.h"

#include <filesystem>
#include <istream>
#include <map>
#include <string>
#include <vector>

/** @brief State while a single OBJ file is read. Used by ObjLoader. */
class ObjParser {
    public:
    explicit ObjParser(std::filesystem::path directory);

    /// Reads one line. Throws if it is malformed.
    void parse_line(const std::string& line);

    /// Computes missing normals and returns the result.
    MeshGeometry finish();

    private:
    void                               parse_face(std::istream& line);
    ObjCorner                          parse_corner(const std::string& text) const;
    int                                find_slot(const std::string& name);
    std::uint32_t                      find_vertex(const ObjCorner& corner);
    void                               compute_missing_normals();

    std::filesystem::path              directory_;

    std::vector<Vec3f>                 positions_;
    std::vector<Vec2f>                 uvs_;
    std::vector<Vec3f>                 normals_;

    MeshGeometry                       geometry_;
    std::vector<ObjCorner>             corners_;    ///< Source of each vertex.
    std::map<ObjCorner, std::uint32_t> vertices_;
    int                                slot_ {-1};
};
