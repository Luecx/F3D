#include "mesh_buffers.h"

MeshBuffers::MeshBuffers(const MeshGeometry& geometry, const std::vector<std::uint32_t>& indices) {
    positions_.set_data(geometry.positions);
    normals_.set_data(geometry.normals);
    uvs_.set_data(geometry.uvs);
    slots_.set_data(geometry.slots);
    indices_.set_data(indices);

    vao_.set_float_attribute(POSITION_ATTRIBUTE, 3, positions_);
    vao_.set_float_attribute(NORMAL_ATTRIBUTE, 3, normals_);
    vao_.set_float_attribute(UV_ATTRIBUTE, 2, uvs_);
    vao_.set_uint_attribute(SLOT_ATTRIBUTE, slots_);
    vao_.set_indices(indices_);
}

void MeshBuffers::draw(const DrawRange& range, int instance_count) const {
    vao_.draw_instanced(range.first_index, range.index_count, instance_count);
}
