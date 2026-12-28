#include "mesh_builder.h"

#include <cmath>

void MeshBuilder::set_slot(const std::string& name) {
    for (std::size_t i = 0; i < geometry_.slot_names.size(); ++i) {
        if (geometry_.slot_names[i] == name) {
            slot_ = static_cast<std::uint32_t>(i);
            return;
        }
    }
    slot_ = static_cast<std::uint32_t>(geometry_.slot_names.size());
    geometry_.slot_names.push_back(name);
    geometry_.slot_indices.emplace_back();
}

std::uint32_t MeshBuilder::add_vertex(const Vec3f& position, const Vec3f& normal, const Vec2f& uv, float occlusion) {
    geometry_.positions.push_back(position);
    geometry_.normals.push_back(normal);
    geometry_.uvs.push_back(uv);
    geometry_.occlusion.push_back(occlusion);
    geometry_.slots.push_back(slot_);
    return static_cast<std::uint32_t>(geometry_.positions.size() - 1);
}

void MeshBuilder::add_triangle(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    auto& indices = geometry_.slot_indices[slot_];
    indices.insert(indices.end(), {a, b, c});
}

void MeshBuilder::add_quad(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    add_triangle(a, b, c);
    add_triangle(a, c, d);
}

void MeshBuilder::add_tube(const std::vector<Vec3f>& points,
                           const std::vector<float>& radii,
                           int                       sides,
                           const Vec2f&              uv_scale,
                           float                     occlusion_start,
                           float                     occlusion_end) {
    constexpr float TWO_PI = 6.2831853f;
    Vec3f           side   = perpendicular((points[1] - points[0]).normalised());
    float           length = 0.0f;
    std::uint32_t   ring   = 0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const Vec3f& before    = points[i > 0 ? i - 1 : 0];
        const Vec3f& after     = points[i + 1 < points.size() ? i + 1 : i];
        const Vec3f  direction = (after - before).normalised();
        // Carry the side along the bend, so that the tube does not twist.
        side                = (side - direction * side.dot(direction)).normalised();
        const Vec3f other   = direction.cross(side);
        length += i > 0 ? (points[i] - points[i - 1]).length() : 0.0f;
        const float t       = static_cast<float>(i) / static_cast<float>(points.size() - 1);

        std::uint32_t first = 0;
        for (int j = 0; j <= sides; ++j) {
            const float         angle  = TWO_PI * static_cast<float>(j % sides) / static_cast<float>(sides);
            const Vec3f         normal = side * std::cos(angle) + other * std::sin(angle);
            const Vec2f         uv {uv_scale[0] * static_cast<float>(j) / static_cast<float>(sides), uv_scale[1] * length};
            const std::uint32_t vertex = add_vertex(points[i] + normal * radii[i], normal, uv, occlusion_start + (occlusion_end - occlusion_start) * t);
            first                      = j == 0 ? vertex : first;
        }
        for (int j = 0; i > 0 && j < sides; ++j) {
            const auto k = static_cast<std::uint32_t>(j);
            add_quad(ring + k, ring + k + 1, first + k + 1, first + k);
        }
        ring = first;
    }
}

Vec3f perpendicular(const Vec3f& direction) {
    const Vec3f other = std::abs(direction[1]) < 0.9f ? Vec3f {0.0f, 1.0f, 0.0f} : Vec3f {1.0f, 0.0f, 0.0f};
    return direction.cross(other).normalised();
}

Vec3f rotated(const Vec3f& vector, const Vec3f& axis, float angle) {
    return vector * std::cos(angle) + axis.cross(vector) * std::sin(angle) + axis * (axis.dot(vector) * (1.0f - std::cos(angle)));
}
