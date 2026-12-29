#include "collision_world.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float CELL_SIZE = 8.0f;

int             cell_index(float coordinate) {
    return static_cast<int>(std::floor(coordinate / CELL_SIZE));
}

std::int64_t cell_key(int x, int z) {
    return static_cast<std::int64_t>(x) * 1000003 + z;
}

Vec3f smallest(const CollisionTriangle& triangle) {
    Vec3f result = triangle.corners[0];
    for (int axis = 0; axis < 3; ++axis) {
        result[axis] = std::min({triangle.corners[0][axis], triangle.corners[1][axis], triangle.corners[2][axis]});
    }
    return result;
}

Vec3f largest(const CollisionTriangle& triangle) {
    Vec3f result = triangle.corners[0];
    for (int axis = 0; axis < 3; ++axis) {
        result[axis] = std::max({triangle.corners[0][axis], triangle.corners[1][axis], triangle.corners[2][axis]});
    }
    return result;
}

/// Closest point of a triangle (Ericson, Real-Time Collision Detection, 5.1.5).
Vec3f closest_point(const CollisionTriangle& triangle, const Vec3f& p) {
    const auto& [a, b, c] = triangle.corners;
    const Vec3f ab        = b - a;
    const Vec3f ac        = c - a;
    const Vec3f ap        = p - a;
    const float d1        = ab.dot(ap);
    const float d2        = ac.dot(ap);
    if (d1 <= 0.0f && d2 <= 0.0f) {
        return a;
    }
    const Vec3f bp = p - b;
    const float d3 = ab.dot(bp);
    const float d4 = ac.dot(bp);
    if (d3 >= 0.0f && d4 <= d3) {
        return b;
    }
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        return a + ab * (d1 / (d1 - d3));
    }
    const Vec3f cp = p - c;
    const float d5 = ab.dot(cp);
    const float d6 = ac.dot(cp);
    if (d6 >= 0.0f && d5 <= d6) {
        return c;
    }
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        return a + ac * (d2 / (d2 - d6));
    }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f) {
        return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    }
    const float sum = va + vb + vc;
    return a + ab * (vb / sum) + ac * (vc / sum);
}

}    // namespace

void CollisionWorld::add(const std::vector<CollisionTriangle>& triangles, const Pose& pose) {
    for (CollisionTriangle triangle : triangles) {
        for (std::size_t i = 0; i < 3; ++i) {
            triangle.corners[i] = pose.to_world(triangle.corners[i]);
            triangle.normals[i] = pose.direction_to_world(triangle.normals[i]);
        }
        const auto  index = static_cast<std::uint32_t>(triangles_.size());
        const Vec3f low   = smallest(triangle);
        const Vec3f high  = largest(triangle);
        for (int x = cell_index(low[0]); x <= cell_index(high[0]); ++x) {
            for (int z = cell_index(low[2]); z <= cell_index(high[2]); ++z) {
                cells_[cell_key(x, z)].push_back(index);
            }
        }
        triangles_.push_back(triangle);
    }
}

void CollisionWorld::focus(const Vec3f& center, float half_size) {
    nearby_.clear();
    const Vec3f low  = center - Vec3f {half_size, half_size, half_size};
    const Vec3f high = center + Vec3f {half_size, half_size, half_size};
    for (int x = cell_index(low[0]); x <= cell_index(high[0]); ++x) {
        for (int z = cell_index(low[2]); z <= cell_index(high[2]); ++z) {
            const auto it = cells_.find(cell_key(x, z));
            if (it == cells_.end()) {
                continue;
            }
            for (const std::uint32_t index : it->second) {
                const Vec3f triangle_low  = smallest(triangles_[index]);
                const Vec3f triangle_high = largest(triangles_[index]);
                bool        inside        = true;
                for (int axis = 0; axis < 3; ++axis) {
                    inside = inside && triangle_low[axis] <= high[axis] && triangle_high[axis] >= low[axis];
                }
                if (inside) {
                    nearby_.push_back(index);
                }
            }
        }
    }
    // A triangle can lie in several cells.
    std::sort(nearby_.begin(), nearby_.end());
    nearby_.erase(std::unique(nearby_.begin(), nearby_.end()), nearby_.end());
}

std::optional<RayHit> CollisionWorld::cast_ray(const Vec3f& origin, const Vec3f& direction, float length) const {
    std::optional<RayHit> result;
    float                 closest = length;

    // The ground is so smooth that a plane is exact enough below a car.
    const Vec3f ground = Vec3f {origin[0], landscape_.height(origin[0], origin[2]), origin[2]};
    const Vec3f normal = landscape_.normal(origin[0], origin[2]);
    const float toward = -direction.dot(normal);
    if (toward > 0.05f) {
        const float distance = (origin - ground).dot(normal) / toward;
        if (distance < closest) {
            closest = std::max(distance, 0.0f);
            result  = RayHit {closest, normal, Surface::Grass};
        }
    }

    for (const std::uint32_t index : nearby_) {
        const CollisionTriangle& triangle = triangles_[index];
        const Vec3f              ab       = triangle.corners[1] - triangle.corners[0];
        const Vec3f              ac       = triangle.corners[2] - triangle.corners[0];
        const Vec3f              p        = direction.cross(ac);
        const float              det      = ab.dot(p);
        if (det <= 1e-7f) {
            continue;    // parallel or from behind
        }
        const Vec3f offset = origin - triangle.corners[0];
        const float u      = offset.dot(p) / det;
        const Vec3f q      = offset.cross(ab);
        const float v      = direction.dot(q) / det;
        const float t      = ac.dot(q) / det;
        if (u < 0.0f || v < 0.0f || u + v > 1.0f || t < 0.0f || t >= closest) {
            continue;
        }
        closest = t;
        result  = RayHit {t, (triangle.normals[0] * (1.0f - u - v) + triangle.normals[1] * u + triangle.normals[2] * v).normalised(), triangle.surface};
    }
    return result;
}

std::vector<SphereContact> CollisionWorld::touch_sphere(const Vec3f& center, float radius) const {
    std::vector<SphereContact> contacts;
    const Vec3f                normal = landscape_.normal(center[0], center[2]);
    const float                above  = (center[1] - landscape_.height(center[0], center[2])) * normal[1];
    if (above < radius) {
        contacts.push_back(SphereContact {normal, radius - above});
    }
    for (const std::uint32_t index : nearby_) {
        const Vec3f offset   = center - closest_point(triangles_[index], center);
        const float distance = offset.length();
        if (distance < radius && distance > 1e-5f) {
            contacts.push_back(SphereContact {offset / distance, radius - distance});
        }
    }
    return contacts;
}
