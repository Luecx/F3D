#include "mesh_data.h"

#include "../logging/logging.h"
#include "../material/shader_group.h"
#include "mtl_loader.h"
#include "obj_loader.h"
#include "resource_manager.h"

#include <algorithm>
#include <numeric>
#include <utility>

MeshData::MeshData(ResourceManager& manager, const std::string& file)
    : ResourceData(file)
    , manager_(manager) {}

MeshData::MeshData(ResourceManager& manager, const std::string& name, MeshGeometry geometry)
    : ResourceData(name)
    , manager_(manager)
    , from_file_(false)
    , geometry_(std::make_unique<MeshGeometry>(std::move(geometry))) {
    for (const std::string& slot_name : geometry_->slot_names) {
        loaded_slots_.push_back(MeshSlot {slot_name, {}});
    }
}

void MeshData::load_to_ram() {
    auto                  geometry = std::make_unique<MeshGeometry>(ObjLoader().load(name()));

    std::vector<MeshSlot> slots;
    for (const std::string& slot_name : geometry->slot_names) {
        MeshSlot slot {slot_name, {}};
        for (const std::string& file : geometry->material_files) {
            if (MtlLoader::contains(file, slot_name)) {
                slot.material = manager_.get_material(file, slot_name, ResourceState::Ram);
                break;
            }
        }
        if (!slot.material && !slot_name.empty()) {
            logging::log(logging::RESOURCES, logging::WARNING, name() + ": material " + slot_name + " not found, using the default material");
        }
        slots.push_back(std::move(slot));
    }

    loaded_slots_ = std::move(slots);
    geometry_     = std::move(geometry);
}

void MeshData::unload_from_ram() {
    if (!from_file_) {
        return;
    }
    geometry_.reset();
    loaded_slots_.clear();
}

bool MeshData::prepare_gpu() {
    // The materials decide the order of the triangles, so they have to be known first.
    return std::all_of(loaded_slots_.begin(), loaded_slots_.end(), [](const MeshSlot& slot) {
        return !slot.material || slot.material->material() || slot.material->state() == ResourceState::Failed;
    });
}

void MeshData::load_to_gpu() {
    slots_ = loaded_slots_;

    // Slots that are drawn with the same shader become neighbours and need only one draw call.
    std::vector<std::uint32_t> order(slots_.size());
    std::iota(order.begin(), order.end(), 0u);
    std::stable_sort(order.begin(), order.end(), [this](std::uint32_t a, std::uint32_t b) {
        const auto group = [this](std::uint32_t slot) { return shader_group_of(slots_[slot].material ? slots_[slot].material->material() : nullptr); };
        return group(a) < group(b);
    });

    std::vector<std::uint32_t> indices;
    ranges_.clear();
    for (const std::uint32_t slot : order) {
        const auto& slot_indices = geometry_->slot_indices[slot];
        if (slot_indices.empty()) {
            continue;
        }
        const DrawRange range {static_cast<std::uint32_t>(indices.size()), static_cast<std::uint32_t>(slot_indices.size())};
        ranges_.push_back(SlotRange {slot, range});
        indices.insert(indices.end(), slot_indices.begin(), slot_indices.end());
    }

    bounds_ = BoundingBox();
    for (const Vec3f& position : geometry_->positions) {
        bounds_.add(position);
    }
    buffers_ = std::make_unique<MeshBuffers>(*geometry_, indices);
}

void MeshData::unload_from_gpu() {
    buffers_.reset();
    slots_.clear();
    ranges_.clear();
}
