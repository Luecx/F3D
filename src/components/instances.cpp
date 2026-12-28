#include "instances.h"

#include "../math/compose_transform.h"

#include <atomic>

InstanceId Instances::add(const Vec3f& position, const Vec3f& rotation, const Vec3f& scale) {
    return add(compose_transform(position, rotation, scale));
}

InstanceId Instances::add(const Mat4f& transform) {
    std::uint32_t slot = 0;
    if (free_slots_.empty()) {
        slot = static_cast<std::uint32_t>(slots_.size());
        slots_.emplace_back();
    } else {
        slot = free_slots_.back();
        free_slots_.pop_back();
    }
    slots_[slot].position = static_cast<std::uint32_t>(instances_.size());

    Instance instance;
    instance.transform = transform;
    instances_.push_back(instance);
    owners_.push_back(slot);
    mark_changed();
    return InstanceId {slot, slots_[slot].generation};
}

bool Instances::set_transform(InstanceId id, const Vec3f& position, const Vec3f& rotation, const Vec3f& scale) {
    return set_transform(id, compose_transform(position, rotation, scale));
}

bool Instances::set_transform(InstanceId id, const Mat4f& transform) {
    Instance* instance = find_mutable(id);
    if (!instance) {
        return false;
    }
    instance->transform = transform;
    mark_changed();
    return true;
}

bool Instances::set_custom(InstanceId id, const Vec4f& custom) {
    Instance* instance = find_mutable(id);
    if (!instance) {
        return false;
    }
    instance->custom = custom;
    mark_changed();
    return true;
}

bool Instances::set_visible(InstanceId id, bool visible) {
    Instance* instance = find_mutable(id);
    if (!instance) {
        return false;
    }
    if (instance->visible != visible) {
        instance->visible = visible;
        mark_changed();
    }
    return true;
}

bool Instances::remove(InstanceId id) {
    if (!find(id)) {
        return false;
    }
    const std::uint32_t position       = slots_[id.index].position;
    instances_[position]               = instances_.back();
    owners_[position]                  = owners_.back();
    slots_[owners_[position]].position = position;
    instances_.pop_back();
    owners_.pop_back();

    ++slots_[id.index].generation;    // makes all copies of the id invalid
    free_slots_.push_back(id.index);
    mark_changed();
    return true;
}

void Instances::clear() {
    for (const std::uint32_t slot : owners_) {
        ++slots_[slot].generation;
        free_slots_.push_back(slot);
    }
    instances_.clear();
    owners_.clear();
    mark_changed();
}

const Instance* Instances::find(InstanceId id) const {
    // A freed slot has a newer generation than every id that was given out for it.
    if (id.index >= slots_.size() || slots_[id.index].generation != id.generation) {
        return nullptr;
    }
    return &instances_[slots_[id.index].position];
}

void Instances::sync() {
    if (!buffer_outdated_) {
        return;
    }
    if (!buffer_) {
        buffer_ = std::make_unique<InstanceBuffer>();
    }
    std::vector<GpuInstance> visible;
    visible.reserve(instances_.size());
    for (const Instance& instance : instances_) {
        if (instance.visible) {
            visible.push_back(GpuInstance {instance.transform, instance.custom});
        }
    }
    buffer_->upload(visible);
    buffer_outdated_ = false;
}

const BoundingBox& Instances::world_bounds(const BoundingBox& model_bounds) {
    if (bounds_outdated_ || model_bounds != model_bounds_) {
        model_bounds_ = model_bounds;
        world_bounds_ = BoundingBox();
        for (const Instance& instance : instances_) {
            if (instance.visible) {
                world_bounds_.add(model_bounds.transformed(instance.transform));
            }
        }
        bounds_outdated_ = false;
    }
    return world_bounds_;
}

Instance* Instances::find_mutable(InstanceId id) {
    return const_cast<Instance*>(find(id));
}

void Instances::mark_changed() {
    static std::atomic<std::uint64_t> last_revision {0};
    revision_        = ++last_revision;
    buffer_outdated_ = true;
    bounds_outdated_ = true;
}
