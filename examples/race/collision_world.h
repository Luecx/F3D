#pragma once

#include "collision_triangle.h"
#include "landscape.h"
#include "pose.h"
#include "ray_hit.h"
#include "sphere_contact.h"

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

/**
 * @brief Everything solid: the triangles of the track and the ground below them.
 *
 * The triangles lie in a grid of square columns. Before the queries, focus() collects those around the car.
 */
class CollisionWorld {
    public:
    explicit CollisionWorld(const Landscape& landscape)
        : landscape_(landscape) {}

    void add(const std::vector<CollisionTriangle>& triangles, const Pose& pose);

    /// All following queries have to lie in the box around @p center.
    void                       focus(const Vec3f& center, float half_size);

    /// The closest hit from the front. @p direction has the length 1.
    std::optional<RayHit>      cast_ray(const Vec3f& origin, const Vec3f& direction, float length) const;

    std::vector<SphereContact> touch_sphere(const Vec3f& center, float radius) const;

    private:
    const Landscape&                                         landscape_;
    std::vector<CollisionTriangle>                           triangles_;
    std::unordered_map<std::int64_t, std::vector<std::uint32_t>> cells_;
    std::vector<std::uint32_t>                               nearby_;
};
