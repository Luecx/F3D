#pragma once

#include "math/mat.h"
#include "resources/mesh_geometry.h"

#include <cstdint>
#include <string>
#include <vector>

/** @brief Collects vertices and triangles for a mesh. */
class MeshBuilder {
    public:
    /// All following vertices belong to this material slot.
    void set_slot(const std::string& name);

    /// Returns the index of the new vertex.
    std::uint32_t add_vertex(const Vec3f& position, const Vec3f& normal, const Vec2f& uv, float occlusion = 1.0f);

    /// Counterclockwise when seen from the front.
    void add_triangle(std::uint32_t a, std::uint32_t b, std::uint32_t c);
    void add_quad(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);

    /// A bent, round branch through the given points.
    /// @param uv_scale How often the texture repeats around it and per unit of length.
    void         add_tube(const std::vector<Vec3f>& points, const std::vector<float>& radii, int sides, const Vec2f& uv_scale, float occlusion_start, float occlusion_end);

    MeshGeometry finish() {
        return std::move(geometry_);
    }

    private:
    MeshGeometry  geometry_;
    std::uint32_t slot_ {0};
};

/// Any vector of length 1 that is perpendicular to @p direction.
Vec3f perpendicular(const Vec3f& direction);

/// Turns @p vector around @p axis, which has the length 1. The angle is in radians.
Vec3f rotated(const Vec3f& vector, const Vec3f& axis, float angle);
