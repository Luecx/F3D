#include "burning.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

constexpr float       CHARRED_WIDTH = 0.35f;    ///< Behind the edge of the fire, until the flames are at their full height.
constexpr float       RADIUS        = 0.30f;    ///< Of a flame relative to its height.
constexpr std::size_t MOST_OUTLETS  = 160;

Vec3f to_world(const Mat4f& transform, const Vec3f& vector, float w) {
    const Vec4f world = transform.matmul(Vec4f {vector[0], vector[1], vector[2], w});
    return Vec3f {world[0], world[1], world[2]};
}

Vec3f scaled(const Vec3f& vector, const Vec3f& scale) {
    return Vec3f {vector[0] * scale[0], vector[1] * scale[1], vector[2] * scale[2]};
}

float smooth(float x) {
    const float t = std::min(std::max(x, 0.0f), 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

}    // namespace

void Burning::update(const ResourceHandle<ModelData>& model, const Instances& instances) {
    flames_.clear();
    if (model != model_) {
        model_ = model;
        mesh_  = model->mesh().with_state(ResourceState::Ram);
        outlets_.clear();
    }
    if (amount <= 0.0f || instances.all().empty() || !mesh_->geometry()) {
        return;
    }
    if (outlets_.empty() || outlet_height_ != flame_height) {
        find_outlets(*mesh_->geometry(), instances.all().front().transform);
        outlet_height_ = flame_height;
    }
    for (const Instance& instance : instances.all()) {
        if (instance.visible) {
            add_flames(instance.transform);
        }
    }
}

Vec3f Burning::start_in_meters() const {
    return scaled(start, scale_);
}

float Burning::reach() const {
    return std::min(amount, 1.0f) * (furthest_ + CHARRED_WIDTH);
}

void Burning::find_outlets(const MeshGeometry& geometry, const Mat4f& transform) {
    constexpr int CANDIDATES = 12;

    for (int axis = 0; axis < 3; ++axis) {
        Vec3f unit;
        unit[axis]   = 1.0f;
        scale_[axis] = to_world(transform, unit, 0.0f).length();
    }
    furthest_ = 0.0f;
    for (const Vec3f& position : geometry.positions) {
        furthest_ = std::max(furthest_, (scaled(position, scale_) - start_in_meters()).length());
    }

    struct Triangle {
        Vec3f a;
        Vec3f ab;
        Vec3f ac;
        Vec3f normal;
    };
    std::vector<Triangle> triangles;
    std::vector<float>    areas;
    float                 total = 0.0f;
    for (const auto& indices : geometry.slot_indices) {
        for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
            const Vec3f a     = scaled(geometry.positions[indices[i]], scale_);
            const Vec3f ab    = scaled(geometry.positions[indices[i + 1]], scale_) - a;
            const Vec3f ac    = scaled(geometry.positions[indices[i + 2]], scale_) - a;
            const Vec3f cross = ab.cross(ac);
            if (cross.length() > 1e-9f) {
                total += cross.length() / 2.0f;
                triangles.push_back({a, ab, ac, cross.normalised()});
                areas.push_back(total);
            }
        }
    }
    outlets_.clear();
    if (triangles.empty()) {
        return;
    }

    // Of several random places, the one that is furthest from all others spreads the flames evenly over any shape.
    const float                           radius = RADIUS * flame_height;
    const std::size_t                     count  = std::min(static_cast<std::size_t>(total / (5.5f * radius * radius)) + 1, MOST_OUTLETS);
    std::mt19937                          random(7);
    std::uniform_real_distribution<float> uniform(0.0f, 1.0f);
    while (outlets_.size() < count) {
        Outlet best;
        float  best_distance = -1.0f;
        for (int i = 0; i < CANDIDATES; ++i) {
            const auto      found    = std::lower_bound(areas.begin(), areas.end(), uniform(random) * total);
            const Triangle& triangle = triangles[std::min(static_cast<std::size_t>(found - areas.begin()), triangles.size() - 1)];
            float           u        = uniform(random);
            float           v        = uniform(random);
            if (u + v > 1.0f) {
                u = 1.0f - u;
                v = 1.0f - v;
            }
            const Outlet candidate {triangle.a + triangle.ab * u + triangle.ac * v, triangle.normal, uniform(random)};
            float        nearest = 1e9f;
            for (const Outlet& other : outlets_) {
                nearest = std::min(nearest, (other.position - candidate.position).length());
            }
            if (nearest > best_distance) {
                best          = candidate;
                best_distance = nearest;
            }
        }
        outlets_.push_back(best);
    }
}

void Burning::add_flames(const Mat4f& transform) {
    const Vec3f to_model {1.0f / scale_[0], 1.0f / scale_[1], 1.0f / scale_[2]};
    float       lowest  = 1e9f;
    float       highest = -1e9f;
    for (const Outlet& outlet : outlets_) {
        const float y = to_world(transform, scaled(outlet.position, to_model), 1.0f)[1];
        lowest        = std::min(lowest, y);
        highest       = std::max(highest, y);
    }
    for (const Outlet& outlet : outlets_) {
        const Vec3f normal = to_world(transform, scaled(outlet.normal, to_model), 0.0f).normalised();
        const float growth = smooth((reach() - (outlet.position - start_in_meters()).length()) / CHARRED_WIDTH);
        if (normal[1] < -0.5f || growth < 0.03f) {
            continue;    // nothing burns downwards
        }
        const Vec3f position = to_world(transform, scaled(outlet.position, to_model), 1.0f);
        const float above    = (position[1] - lowest) / std::max(highest - lowest, 1e-3f);

        // The gas of the lower flames also feeds the upper ones.
        const float size = (0.65f + 0.5f * above) * (0.75f + 0.5f * outlet.variation);
        Flame       flame;
        flame.height     = flame_height * size * growth;
        flame.radius     = RADIUS * flame_height * std::sqrt(size * growth);
        flame.position   = position + normal * (0.25f * flame.radius) - Vec3f {0.0f, 0.12f * flame.height, 0.0f};
        flame.lean       = lean * (size * growth);
        flame.speed      = speed * (0.9f + 0.2f * outlet.variation);
        flame.turbulence = turbulence;
        flame.intensity  = intensity;
        flame.foot       = 0.35f;    // they come out of a wall, not of a pile of wood
        flames_.push_back(flame);
    }
}
