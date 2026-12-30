#include "shield_target_system.h"

#include "components/instances.h"
#include "math/compose_transform.h"
#include "math/transformation.h"
#include "shield/shield_hits.h"

#include <algorithm>
#include <cmath>

ShieldTargetSystem::ShieldTargetSystem(ecs::EntityID shield, ecs::EntityID bolts, const MeshGeometry& surface, const Vec3f& position, float yaw)
    : shield_(shield)
    , bolts_(bolts)
    , to_world_(compose_transform(position, {0.0f, yaw, 0.0f}, {1.0f, 1.0f, 1.0f}))
    , yaw_(yaw) {
    for (const auto& indices : surface.slot_indices) {
        for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
            const Vec3f& a = surface.positions[indices[i]];
            triangles_.push_back(Triangle {a, surface.positions[indices[i + 1]] - a, surface.positions[indices[i + 2]] - a});
        }
    }
}

void ShieldTargetSystem::process(ecs::ECS* ecs, double delta) {
    constexpr float SPEED   = 26.0f;    // meters per second
    const auto      seconds = static_cast<float>(delta);

    pause_ -= seconds;
    if (pause_ <= 0.0f) {
        fire(*ecs);
    }
    auto& instances = *(*ecs)[bolts_].get<Instances>();
    for (Bolt& bolt : flying_) {
        bolt.distance -= SPEED * seconds;
        if (bolt.distance > 0.0f) {
            instances.set_transform(bolt.instance, transform_of(bolt));
        } else {
            instances.remove(bolt.instance);
            (*ecs)[shield_].get<ShieldHits>()->add(bolt.target);
        }
    }
    flying_.erase(std::remove_if(flying_.begin(), flying_.end(), [](const Bolt& bolt) { return bolt.distance <= 0.0f; }), flying_.end());
}

void ShieldTargetSystem::fire(ecs::ECS& ecs) {
    constexpr float START      = 14.0f;    // meters in front of the shield
    constexpr float DEG_TO_RAD = 3.14159265f / 180.0f;

    // Any triangle is a good aim, but the bolt may hit something in front of it.
    std::uniform_real_distribution<float> uniform(0.0f, 1.0f);
    const float                           angle  = 1.8f * (uniform(random_) - 0.5f) - 0.2f - yaw_ * DEG_TO_RAD;    // from the side of the first view
    const float                           height = 0.3f + 0.4f * uniform(random_);
    const float                           side   = std::sqrt(1.0f - height * height);
    const Vec3f                           backwards {std::sin(angle) * side, height, std::cos(angle) * side};
    const Triangle&                       aim   = triangles_[random_() % triangles_.size()];
    const Vec3f                           start = aim.a + (aim.ab + aim.ac) * (1.0f / 3.0f) + backwards * START;
    const auto                            way   = trace(start, backwards * -1.0f);
    if (!way) {
        return;    // tries again in the next frame
    }

    // Single shots and salvos take turns.
    if (salvo_ == 0) {
        salvo_ = random_() % 3 == 0 ? 4 : 1;
    }
    --salvo_;
    pause_ = salvo_ > 0 ? 0.16f : 1.5f;
    Bolt bolt {InstanceId {}, start - backwards * *way, backwards, *way};
    bolt.instance = ecs[bolts_].get<Instances>()->add(transform_of(bolt));
    flying_.push_back(bolt);
}

std::optional<float> ShieldTargetSystem::trace(const Vec3f& start, const Vec3f& direction) const {
    std::optional<float> nearest;
    for (const Triangle& triangle : triangles_) {
        const Vec3f p           = direction.cross(triangle.ac);
        const float determinant = triangle.ab.dot(p);
        if (std::abs(determinant) < 1e-9f) {
            continue;
        }
        const Vec3f s = start - triangle.a;
        const Vec3f q = s.cross(triangle.ab);
        const float u = s.dot(p) / determinant;
        const float v = direction.dot(q) / determinant;
        const float t = triangle.ac.dot(q) / determinant;
        if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f && t > 0.0f && (!nearest || t < *nearest)) {
            nearest = t;
        }
    }
    return nearest;
}

Mat4f ShieldTargetSystem::transform_of(const Bolt& bolt) const {
    const Vec3f position = bolt.target + bolt.backwards * bolt.distance;
    return to_world_.matmul(Transformation::look_at(position, bolt.target).global_matrix());
}
