#pragma once

#include "car_view.h"
#include "landscape.h"
#include "random.h"
#include "rendering/renderer_master.h"
#include "track.h"

#include <map>
#include <string>
#include <utility>

/** @brief Fills the scene of a renderer with the track, everything around it and the cars. */
class RaceScene {
    public:
    RaceScene(RendererMaster& renderer, const Track& track, const Landscape& landscape);

    void     create();

    /// Models of the car of the player and the transparent one of the best run.
    CarView  create_car();
    CarView  create_ghost();

    /// Moves the area with shadows to @p focus.
    void     move_shadows(const Vec3f& focus);

    private:
    void                         create_light();
    void                         create_materials();
    void                         create_track();
    void                         create_ground();
    void                         create_trees();
    void                         create_rocks();
    void                         create_spectators();
    void                         create_curve_signs();

    /// @param texture May be empty.
    void                         add_material(const std::string& slot, const Vec3f& color, float roughness, float metallic = 0.0f, const std::string& texture = {});
    ResourceHandle<ModelData>    model(const std::string& name, MeshGeometry geometry, const ModelData::Overrides& materials);
    ecs::EntityID                add_entity(const ResourceHandle<ModelData>& model, bool casts_shadows = true, bool double_sided = false);

    /// Adds an instance to the entity of the square it lies in, so that the renderer can skip what is not visible.
    void                         place(const ResourceHandle<ModelData>& model, const Vec3f& position, const Vec3f& rotation, const Vec3f& scale, bool double_sided);

    /// Free of the road, the start area and the hills are not too steep.
    bool                         is_free(float x, float z, float distance) const;

    RendererMaster&              renderer_;
    const Track&                 track_;
    const Landscape&             landscape_;
    Random                       random_ {77};
    ecs::EntityID                sun_;
    Vec3f                        to_sun_;

    ModelData::Overrides         materials_;    ///< One for each slot name of all meshes.
    std::map<std::pair<const ModelData*, std::pair<int, int>>, ecs::EntityID> cells_;
};
