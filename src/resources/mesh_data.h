#pragma once

#include "../math/bounding_box.h"
#include "mesh_buffers.h"
#include "mesh_geometry.h"
#include "mesh_slot.h"
#include "resource_data.h"
#include "slot_range.h"

#include <memory>
#include <string>
#include <vector>

class ResourceManager;

/**
 * @brief Geometry from an OBJ file or from the application.
 *
 * A mesh only knows material slots and their default materials. Which material a slot really uses is decided
 * by the ModelData, so several models can share the same geometry.
 */
class MeshData : public ResourceData {
    public:
    /// The geometry of an OBJ file.
    MeshData(ResourceManager& manager, const std::string& file);

    /// Geometry that was created by the application. It always stays in RAM. The slots have no default materials.
    MeshData(ResourceManager& manager, const std::string& name, MeshGeometry geometry);

    /// The triangles or nullptr while they are not in RAM. Require ResourceState::Ram to keep them there.
    const MeshGeometry* geometry() const {
        return is_loading() ? nullptr : geometry_.get();
    }

    // Available as soon as the mesh is on the GPU.
    const std::vector<MeshSlot>& slots() const {
        return slots_;
    }
    const std::vector<SlotRange>& ranges() const {
        return ranges_;
    }    ///< Ordered as in the index buffer.
    const BoundingBox& bounds() const {
        return bounds_;
    }

    DrawCount draw(const DrawRange& range, int instance_count, Primitive primitive = Primitive::Triangles) const {
        return buffers_->draw(range, instance_count, primitive);
    }

    protected:
    void load_to_ram() override;
    void unload_from_ram() override;
    bool has_ram_data() const override {
        return geometry_ != nullptr;
    }
    bool prepare_gpu() override;
    void load_to_gpu() override;
    void unload_from_gpu() override;

    private:
    ResourceManager&              manager_;

    bool                          from_file_ {true};
    std::unique_ptr<MeshGeometry> geometry_;
    std::vector<MeshSlot>         loaded_slots_;    ///< Belongs to geometry_, becomes slots_ with the upload.

    std::vector<MeshSlot>         slots_;
    std::vector<SlotRange>        ranges_;
    BoundingBox                   bounds_;
    std::unique_ptr<MeshBuffers>  buffers_;
};
