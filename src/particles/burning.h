#pragma once

#include "../components/instances.h"
#include "../ecs/ecs.h"
#include "../resources/mesh_geometry.h"
#include "../resources/model_data.h"
#include "../resources/resource_handle.h"
#include "flame.h"

#include <vector>

/**
 * @brief Lets the model of an entity burn: flames come out of its surface, which chars and glows.
 *
 * The fire starts at one point and spreads from there. All instances of the entity burn alike and should have the same scale. Only
 * opaque and transparent PBR materials char. Smoke, sparks and light need components of their own.
 */
class Burning : public ecs::ComponentOf<Burning> {
    public:
    float amount {1.0f};      ///< How far the fire has spread, from 0 to 1.
    float duration {0.0f};    ///< Seconds until the BurningSystem has spread it over the whole object. With 0 only you change the amount.
    Vec3f start {0.0f, 0.0f, 0.0f};    ///< Where it starts, in the space of the model. May change until the first image.

    float flame_height {0.9f};         ///< In meters. The number of flames follows from it.
    float speed {1.0f};
    float turbulence {1.0f};
    float intensity {1.0f};
    Vec3f lean {0.0f, 0.0f, 0.0f};    ///< How far the wind moves the tips. Only x and z are used.

    /// Finds the flames for the next image.
    void                      update(const ResourceHandle<ModelData>& model, const Instances& instances);

    const std::vector<Flame>& flames() const {
        return flames_;
    }

    /// Start in the space of the model, but in meters.
    Vec3f start_in_meters() const;

    /// Everything that is closer to the start has caught fire. In meters.
    float reach() const;

    private:
    /// A place on the surface where a flame can come out.
    struct Outlet {
        Vec3f position;
        Vec3f normal;
        float variation;    ///< From 0 to 1.
    };

    void                      find_outlets(const MeshGeometry& geometry, const Mat4f& transform);
    void                      add_flames(const Mat4f& transform);

    ResourceHandle<ModelData> model_;
    ResourceHandle<MeshData>  mesh_;    ///< Keeps the triangles in RAM.
    std::vector<Outlet>       outlets_;
    float                     outlet_height_ {0.0f};    ///< The flame height that the outlets were made for.
    Vec3f                     scale_ {1.0f, 1.0f, 1.0f};
    float                     furthest_ {0.0f};    ///< Largest distance to the start, in meters.
    std::vector<Flame>        flames_;
};
