#pragma once

#include "material/shield_material.h"
#include "math/mat.h"
#include "particles/particle_settings.h"
#include "rendering/renderer_master.h"

#include <array>
#include <map>
#include <memory>
#include <string>
#include <utility>

/** @brief Blocks, a ramp, stairs and other simple shapes with a test texture that float above the sea. */
class BlockScene {
    public:
    explicit BlockScene(RendererMaster& renderer);

    void          create();

    /// Position and rotation of the first view.
    ecs::EntityID create_camera(const Vec3f& position, const Vec3f& rotation);

    private:
    enum class Paint { Metal, Orange, Teal, Charcoal, Stone, Wood, Silver, Gold };

    void                         create_light();
    void                         create_sea_surface();
    void                         create_materials();
    void                         create_shapes();

    /// A flat slope that rises out of the sea and two shapes that stand in it.
    void                         create_shore();

    /// Two bodies of polished metal that mirror everything around them, also each other.
    void                         create_polished_bodies();
    void                         add_polished_body(Paint paint, const Vec3f& color, const Vec3f& position, const Vec3f& size, float yaw);

    /// Two campfires to compare: the flames of the left one are particles, those of the right one a Fire.
    void                         create_campfires();

    /// Glowing logs in a ring of stones with sparks, smoke and a flickering light, but without flames.
    void                         add_fireplace(const Vec3f& center);

    /// A wooden crate that catches fire at a lower corner. The fire spreads until all of it burns.
    void                         create_burning_crate();

    /// An engine on a stand that blows over the water.
    void                         create_engine();

    /// A shield that lies tightly around a car and one that is a body of its own. Bolts hit both all the time.
    void                         create_shields();
    void                         add_shield(const MeshGeometry& shape, std::unique_ptr<ShieldMaterial> material, ecs::EntityID bolts, const Vec3f& position, float yaw);

    ModelData::Overrides         car_materials();

    /// The same material for all slots.
    static ModelData::Overrides  everywhere(const MeshGeometry& geometry, const ResourceHandle<MaterialData>& material);

    /// A car as a hologram above a projector.
    void                         create_hologram();

    /// @param rotation Turns the direction of the particles.
    ecs::EntityID                add_emitter(const ParticleSettings& settings, const Vec3f& position, const Vec3f& rotation = {0.0f, 0.0f, 0.0f});

    /// A camera and a large screen that shows its image. The camera sees the screen, too.
    void                         create_display();

    /// Two portals that face each other.
    void                         create_portals();

    /// A panel for the image of a view in a frame of blocks.
    /// @param position The center of the panel, which faces along z before it is turned by @p yaw.
    ecs::EntityID                add_panel(Paint paint, const Vec3f& position, float yaw, const Vec2f& size);

    ResourceHandle<MaterialData> paint_material(const std::string& name, float metallic, float roughness, const std::string& normal_map = {});

    /// An entity for all instances of one shape in one color.
    ecs::EntityID                add_shape(const std::string& name, MeshGeometry geometry, Paint paint);
    void                         place(ecs::EntityID shape, const Vec3f& position, const Vec3f& rotation = {0.0f, 0.0f, 0.0f}, const Vec3f& scale = {1.0f, 1.0f, 1.0f});

    /// @param position The corner with the smallest coordinates.
    void                         add_block(Paint paint, const Vec3f& position, const Vec3f& size, const Vec3f& rotation = {0.0f, 0.0f, 0.0f});

    RendererMaster&                                              renderer_;
    std::map<Paint, ResourceHandle<MaterialData>>                paints_;
    std::map<std::pair<Paint, std::array<float, 3>>, ecs::EntityID> blocks_;    ///< One entity per color and size.
};
