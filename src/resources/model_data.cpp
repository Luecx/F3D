#include "model_data.h"

#include "../logging/logging.h"
#include "../material/material_manager.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

ModelData::ModelData(const std::string& name, ResourceHandle<MeshData> mesh, Overrides overrides)
    : ResourceData(name)
    , mesh_(mesh.with_state(ResourceState::Drive))
    , overrides_(std::move(overrides)) {
    // Overrides wait for the model, they are loaded only when the model is.
    for (auto& [slot, material] : overrides_) {
        material = material.with_state(ResourceState::Drive);
    }
}

bool ModelData::has_group(ShaderGroup group) const {
    return std::any_of(groups_.begin(), groups_.end(), [group](const DrawGroup& entry) { return entry.group == group; });
}

int ModelData::draw(ShaderGroup group, int instance_count) const {
    material_table_->bind(MATERIAL_TABLE_BINDING);
    int draw_calls = 0;
    for (const DrawGroup& entry : groups_) {
        if (entry.group == group) {
            mesh_->draw(entry.range, instance_count);
            ++draw_calls;
        }
    }
    return draw_calls;
}

int ModelData::draw_solid_geometry(int instance_count) const {
    int       draw_calls = 0;
    DrawRange range;    // neighbouring groups are drawn together
    for (const DrawGroup& entry : groups_) {
        if (entry.group != ShaderGroup::Foliage) {
            if (range.index_count == 0) {
                range.first_index = entry.range.first_index;
            }
            range.index_count += entry.range.index_count;
        } else if (range.index_count > 0) {
            mesh_->draw(range, instance_count);
            ++draw_calls;
            range = DrawRange {};
        }
    }
    if (range.index_count > 0) {
        mesh_->draw(range, instance_count);
        ++draw_calls;
    }
    return draw_calls;
}

bool ModelData::prepare_gpu() {
    if (!gpu_mesh_) {
        gpu_mesh_ = mesh_.with_state(ResourceState::Gpu);
    }
    if (mesh_->state() == ResourceState::Failed) {
        throw std::runtime_error("mesh failed to load");
    }
    if (mesh_->state() != ResourceState::Gpu) {
        return false;
    }
    if (materials_.empty()) {
        assign_materials();
    }
    return std::all_of(materials_.begin(), materials_.end(), [](const auto& material) {
        return !material || material->state() == ResourceState::Gpu || material->state() == ResourceState::Failed;
    });
}

void ModelData::load_to_gpu() {
    std::vector<std::uint32_t> table;
    for (const auto& material : materials_) {
        table.push_back(material ? material->index() : MaterialManager::DEFAULT_INDEX);
    }
    material_table_ = std::make_unique<SSBOData>();
    material_table_->set_data(table);
    groups_ = build_groups();
}

void ModelData::unload_from_gpu() {
    material_table_.reset();
    groups_.clear();
    materials_.clear();
    gpu_mesh_.reset();
}

void ModelData::refresh_gpu() {
    // A material that became transparent has to move to another pass.
    groups_ = build_groups();
}

void ModelData::assign_materials() {
    for (const MeshSlot& slot : mesh_->slots()) {
        const auto  override_material = overrides_.find(slot.name);
        const auto& material          = override_material != overrides_.end() ? override_material->second : slot.material;
        materials_.push_back(material.with_state(ResourceState::Gpu));
    }
    for (const auto& [name, material] : overrides_) {
        const auto& slots = mesh_->slots();
        if (std::none_of(slots.begin(), slots.end(), [&name = name](const MeshSlot& slot) { return slot.name == name; })) {
            logging::log(logging::RESOURCES, logging::WARNING, this->name() + ": the mesh has no material slot " + name);
        }
    }
}

std::vector<DrawGroup> ModelData::build_groups() const {
    std::vector<DrawGroup> groups;
    for (const SlotRange& slot : mesh_->ranges()) {
        const auto&       material = materials_[slot.slot];
        const ShaderGroup group    = shader_group_of(material ? material->material() : nullptr);
        if (!groups.empty() && groups.back().group == group) {
            groups.back().range.index_count += slot.range.index_count;
        } else {
            groups.push_back(DrawGroup {group, slot.range});
        }
    }
    return groups;
}
