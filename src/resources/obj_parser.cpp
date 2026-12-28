#include "obj_parser.h"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

Vec3f read_vec3(std::istream& line) {
    Vec3f result;
    if (!(line >> result[0] >> result[1] >> result[2])) {
        throw std::runtime_error("expected three numbers");
    }
    return result;
}

std::string rest_of_line(std::istream& line) {
    std::string text;
    std::getline(line >> std::ws, text);
    const auto end = text.find_last_not_of(" \t\r");
    return end == std::string::npos ? "" : text.substr(0, end + 1);
}

/// Converts an OBJ index (starts at 1, negative counts from the end) to an array index.
int to_array_index(const std::string& text, std::size_t count) {
    if (text.empty()) {
        return -1;
    }
    const int  value = std::stoi(text);
    const long index = value < 0 ? static_cast<long>(count) + value : static_cast<long>(value) - 1;
    if (index < 0 || index >= static_cast<long>(count)) {
        throw std::runtime_error("index " + text + " is out of range");
    }
    return static_cast<int>(index);
}

}    // namespace

ObjParser::ObjParser(std::filesystem::path directory)
    : directory_(std::move(directory)) {}

void ObjParser::parse_line(const std::string& line) {
    std::istringstream stream(line);
    std::string        keyword;
    stream >> keyword;

    if (keyword == "v") {
        positions_.push_back(read_vec3(stream));
    } else if (keyword == "vn") {
        normals_.push_back(read_vec3(stream));
    } else if (keyword == "vt") {
        Vec2f uv;
        stream >> uv[0] >> uv[1];
        uvs_.push_back(uv);
    } else if (keyword == "f") {
        parse_face(stream);
    } else if (keyword == "usemtl") {
        slot_ = find_slot(rest_of_line(stream));
    } else if (keyword == "mtllib") {
        const std::string file = rest_of_line(stream);
        if (std::filesystem::exists(directory_ / file)) {
            geometry_.material_files.push_back((directory_ / file).string());
            return;
        }
        // Not a file name with spaces, so it is a list of files.
        std::istringstream names(file);
        for (std::string name; names >> name;) {
            geometry_.material_files.push_back((directory_ / name).string());
        }
    }
}

MeshGeometry ObjParser::finish() {
    // A material without faces needs no slot data, but keeps its index because vertices refer to it.
    if (geometry_.positions.empty()) {
        throw std::runtime_error("no triangles found");
    }
    compute_missing_normals();
    return std::move(geometry_);
}

void ObjParser::parse_face(std::istream& line) {
    if (slot_ < 0) {
        slot_ = find_slot("");    // triangles before the first usemtl
    }
    std::vector<std::uint32_t> polygon;
    for (std::string text; line >> text;) {
        polygon.push_back(find_vertex(parse_corner(text)));
    }
    if (polygon.size() < 3) {
        throw std::runtime_error("a face needs at least three corners");
    }
    auto& indices = geometry_.slot_indices[static_cast<std::size_t>(slot_)];
    for (std::size_t i = 2; i < polygon.size(); ++i) {
        indices.insert(indices.end(), {polygon[0], polygon[i - 1], polygon[i]});
    }
}

ObjCorner ObjParser::parse_corner(const std::string& text) const {
    // position, position/uv, position//normal or position/uv/normal
    std::string        parts[3];
    std::istringstream stream(text);
    for (std::string& part : parts) {
        std::getline(stream, part, '/');
    }
    ObjCorner corner;
    corner.position = to_array_index(parts[0], positions_.size());
    corner.uv       = to_array_index(parts[1], uvs_.size());
    corner.normal   = to_array_index(parts[2], normals_.size());
    corner.slot     = slot_;
    if (corner.position < 0) {
        throw std::runtime_error("a corner has no position");
    }
    return corner;
}

int ObjParser::find_slot(const std::string& name) {
    for (std::size_t i = 0; i < geometry_.slot_names.size(); ++i) {
        if (geometry_.slot_names[i] == name) {
            return static_cast<int>(i);
        }
    }
    geometry_.slot_names.push_back(name);
    geometry_.slot_indices.emplace_back();
    return static_cast<int>(geometry_.slot_names.size()) - 1;
}

std::uint32_t ObjParser::find_vertex(const ObjCorner& corner) {
    const auto [entry, is_new] = vertices_.try_emplace(corner, static_cast<std::uint32_t>(corners_.size()));
    if (is_new) {
        corners_.push_back(corner);
        geometry_.positions.push_back(positions_[static_cast<std::size_t>(corner.position)]);
        geometry_.uvs.push_back(corner.uv >= 0 ? uvs_[static_cast<std::size_t>(corner.uv)] : Vec2f {0.0f, 0.0f});
        geometry_.normals.push_back(corner.normal >= 0 ? normals_[static_cast<std::size_t>(corner.normal)] : Vec3f {0.0f, 0.0f, 0.0f});
        geometry_.slots.push_back(static_cast<std::uint32_t>(corner.slot));
    }
    return entry->second;
}

void ObjParser::compute_missing_normals() {
    // Sum per position and not per vertex, so that seams in the uv coordinates stay invisible.
    std::vector<Vec3f> sums(positions_.size());
    for (const auto& indices : geometry_.slot_indices) {
        for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
            const Vec3f& a = geometry_.positions[indices[i]];
            const Vec3f& b = geometry_.positions[indices[i + 1]];
            const Vec3f& c = geometry_.positions[indices[i + 2]];
            // The length of the cross product weights the triangle by its area.
            const Vec3f normal = (b - a).cross(c - a);
            for (std::size_t corner = i; corner < i + 3; ++corner) {
                sums[static_cast<std::size_t>(corners_[indices[corner]].position)] += normal;
            }
        }
    }
    for (std::size_t i = 0; i < corners_.size(); ++i) {
        if (corners_[i].normal < 0) {
            const Vec3f& sum     = sums[static_cast<std::size_t>(corners_[i].position)];
            geometry_.normals[i] = sum.length() > 0.0f ? sum.normalised() : Vec3f {0.0f, 1.0f, 0.0f};
        }
    }
}
