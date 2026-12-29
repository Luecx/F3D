#pragma once

#include "math/mat.h"
#include "rendering/renderer_master.h"

#include <array>
#include <map>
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
    enum class Paint { Metal, Orange, Teal, Polished };

    void                         create_light();
    void                         create_sea_surface();
    void                         create_materials();
    void                         create_shapes();

    /// A body of polished metal that mirrors everything around it.
    void                         create_polished_body();

    ResourceHandle<MaterialData> paint_material(const std::string& name, float metallic, float roughness, const std::string& normal_map = {});

    /// An entity for all instances of one shape in one color.
    ecs::EntityID                add_shape(const std::string& name, MeshGeometry geometry, Paint paint);
    void                         place(ecs::EntityID shape, const Vec3f& position, const Vec3f& rotation = {0.0f, 0.0f, 0.0f});

    /// @param position The corner with the smallest coordinates.
    void                         add_block(Paint paint, const Vec3f& position, const Vec3f& size, const Vec3f& rotation = {0.0f, 0.0f, 0.0f});

    RendererMaster&                                              renderer_;
    std::map<Paint, ResourceHandle<MaterialData>>                paints_;
    std::map<std::pair<Paint, std::array<float, 3>>, ecs::EntityID> blocks_;    ///< One entity per color and size.
};
