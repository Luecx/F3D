#pragma once

#include "components/instance_id.h"
#include "ecs/ecs.h"
#include "math/mat.h"
#include "resources/mesh_geometry.h"

#include <optional>
#include <random>
#include <vector>

/** @brief Fires glowing bolts at a shield of any shape, so that it is hit all the time. */
class ShieldTargetSystem : public ecs::System {
    public:
    /// @param bolts An entity whose instances are the bolts. The model points along z.
    /// @param surface The shape of the shield, which has a single instance without a scale.
    /// @param yaw Of that instance, in degrees.
    ShieldTargetSystem(ecs::EntityID shield, ecs::EntityID bolts, const MeshGeometry& surface, const Vec3f& position, float yaw);

    protected:
    void process(ecs::ECS* ecs, double delta) override;

    private:
    struct Triangle {
        Vec3f a;
        Vec3f ab;
        Vec3f ac;
    };

    /// All vectors are in the space of the shield.
    struct Bolt {
        InstanceId instance;
        Vec3f      target;
        Vec3f      backwards;    ///< From the target to where it comes from.
        float      distance;     ///< To the target, in meters.
    };

    void fire(ecs::ECS& ecs);

    /// Distance until a ray hits the shield.
    std::optional<float>  trace(const Vec3f& start, const Vec3f& direction) const;
    Mat4f                 transform_of(const Bolt& bolt) const;

    ecs::EntityID         shield_;
    ecs::EntityID         bolts_;
    Mat4f                 to_world_;
    float                 yaw_;
    std::vector<Triangle> triangles_;    ///< In the space of the shield.
    std::vector<Bolt>     flying_;
    std::mt19937          random_ {5};
    float                 pause_ {0.5f};    ///< Seconds until the next bolt.
    int                   salvo_ {0};       ///< Bolts that are left in the current salvo.
};
