#pragma once

#include "components/model_component.h"
#include "math/mat.h"
#include "random.h"
#include "rendering/renderer_master.h"
#include "river_valley.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Fills the scene of a renderer with a river in a forest.
 *
 * Everything is distributed over square cells. A cell has one entity per model, so the renderer can skip what is
 * outside of the view and switch to simpler models in the distance.
 */
class ForestScene {
    public:
    explicit ForestScene(RendererMaster& renderer);

    void          create();

    /// Position and rotation of the first view.
    ecs::EntityID create_camera(const Vec3f& position, const Vec3f& rotation);

    private:
    /// One look of a plant or rock, with a simpler model for the distance.
    struct Kind {
        ResourceHandle<ModelData> detailed;
        ResourceHandle<ModelData> simple;               ///< May be empty.
        float                     switch_distance;      ///< From here on the simple model is drawn.
        float                     max_distance;
        bool                      casts_shadows;
        bool                      double_sided;
        float                     cell_size;
    };

    void                         create_light();
    void                         create_materials();
    void                         create_valley();
    void                         create_rocks();
    void                         create_trees();
    void                         create_undergrowth();

    TextureLayer                 texture_layer(const std::string& name);
    ResourceHandle<MaterialData> bark(const std::string& name, float roughness);
    ResourceHandle<MaterialData> leaves(const std::string& texture, const Vec3f& translucency);
    ResourceHandle<MaterialData> blades(const Vec3f& color, const Vec3f& translucency);
    ResourceHandle<ModelData>    model(const std::string& name, MeshGeometry geometry, const ModelData::Overrides& materials);

    /// Adds an instance to the cell it lies in.
    void                         place(const Kind& kind, const Vec3f& position, const Vec3f& rotation, const Vec3f& scale, const Vec4f& custom = {0.0f, 0.0f, 0.0f, 0.0f});
    void                         place(const Kind& kind, const Vec3f& position, const Mat4f& transform, const Vec4f& custom);
    ecs::EntityID                cell_entity(const ResourceHandle<ModelData>& model, const Kind& kind, int x, int z, float min_distance, float max_distance);

    /// A little darker or lighter and more yellow or blue.
    Vec4f                        random_tint(float strength);

    RendererMaster&              renderer_;
    RiverValley                  valley_;
    Random                       random_ {2024};

    ResourceHandle<MaterialData> ground_;
    ResourceHandle<MaterialData> rock_;
    ResourceHandle<MaterialData> water_;

    std::map<std::pair<const ModelData*, std::pair<int, int>>, ecs::EntityID> cells_;
    std::vector<Vec3f>                                                        trunks_;    ///< Position and free radius of all trees.
};
