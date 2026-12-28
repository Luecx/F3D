#pragma once

#include "../gldata/ssbo_data.h"
#include "../material/shader_group.h"
#include "../math/bounding_box.h"
#include "draw_group.h"
#include "material_data.h"
#include "mesh_data.h"
#include "resource_data.h"
#include "resource_handle.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * @brief A mesh plus the material of each slot. This is what gets drawn.
 *
 * The slots are assigned through a small table on the GPU: vertex -> slot -> material. All parts with the same
 * shader are drawn in a single call, no matter how many materials they use.
 */
class ModelData : public ResourceData {
    public:
    using Overrides                                = std::map<std::string, ResourceHandle<MaterialData>>;

    static constexpr GLuint MATERIAL_TABLE_BINDING = 4;

    /// @param overrides Materials that replace the default material of a slot, by slot name.
    ModelData(const std::string& name, ResourceHandle<MeshData> mesh, Overrides overrides);

    const ResourceHandle<MeshData>& mesh() const {
        return mesh_;
    }

    // Available as soon as the model is on the GPU.
    const BoundingBox& bounds() const {
        return mesh_->bounds();
    }
    const std::vector<DrawGroup>& groups() const {
        return groups_;
    }
    bool has_group(ShaderGroup group) const;

    /// Draws all parts that belong to a shader group. Returns the number of draw calls.
    int draw(ShaderGroup group, int instance_count) const;

    /// Draws everything without holes and ignores the materials. Foliage is left out, its shape depends on the
    /// texture. Returns the number of draw calls.
    int draw_solid_geometry(int instance_count) const;

    protected:
    void load_to_ram() override {}    // the mesh is a resource of its own
    void unload_from_ram() override {}
    bool has_ram_data() const override {
        return true;
    }
    bool prepare_gpu() override;
    void load_to_gpu() override;
    void unload_from_gpu() override;
    void refresh_gpu() override;

    private:
    void                                      assign_materials();
    std::vector<DrawGroup>                    build_groups() const;

    ResourceHandle<MeshData>                  mesh_;    ///< Only a reference, gpu_mesh_ requests the loading.
    Overrides                                 overrides_;

    ResourceHandle<MeshData>                  gpu_mesh_;
    std::vector<ResourceHandle<MaterialData>> materials_;    ///< One per slot, may be empty.
    std::unique_ptr<SSBOData>                 material_table_;
    std::vector<DrawGroup>                    groups_;
};
