#pragma once

#include "../ecs/ecs.h"
#include "../gldata/instance_buffer.h"
#include "../math/bounding_box.h"
#include "instance.h"
#include "instance_id.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

/**
 * @brief All instances of the entity's model and the buffer they are drawn from.
 *
 * Every change marks the buffer as outdated, the renderer uploads it before the next frame. The buffer is
 * created with the first upload, so entities can be set up without OpenGL. They must be destroyed on the
 * render thread.
 *
 * All functions that take an InstanceId return false if that instance has been removed.
 */
class Instances : public ecs::ComponentOf<Instances> {
    public:
    /// @param rotation Euler angles in degrees.
    InstanceId add(const Vec3f& position, const Vec3f& rotation = {0.0f, 0.0f, 0.0f}, const Vec3f& scale = {1.0f, 1.0f, 1.0f});
    InstanceId add(const Mat4f& transform);

    bool       set_transform(InstanceId id, const Vec3f& position, const Vec3f& rotation = {0.0f, 0.0f, 0.0f}, const Vec3f& scale = {1.0f, 1.0f, 1.0f});
    bool       set_transform(InstanceId id, const Mat4f& transform);
    bool       set_custom(InstanceId id, const Vec4f& custom);
    bool       set_visible(InstanceId id, bool visible);

    bool       remove(InstanceId id);
    void       clear();

    /// The instance or nullptr if it has been removed. Valid until the next change.
    const Instance* find(InstanceId id) const;

    /// In no particular order. Valid until the next change.
    const std::vector<Instance>& all() const {
        return instances_;
    }

    std::size_t     count() const {
        return instances_.size();
    }

    /// A number that no other content of any instances has. Changes with every change.
    std::uint64_t revision() const {
        return revision_;
    }

    /// Uploads the visible instances if something changed. Called by the renderer.
    void sync();

    /// The buffer or nullptr before the first sync().
    const InstanceBuffer* buffer() const {
        return buffer_.get();
    }

    /// The box around all visible instances of a model with the given bounds.
    const BoundingBox& world_bounds(const BoundingBox& model_bounds);

    private:
    /// Connects an id with the current place of its instance.
    struct Slot {
        std::uint32_t generation {0};
        std::uint32_t position {0};
    };

    Instance*                       find_mutable(InstanceId id);
    void                            mark_changed();

    std::vector<Instance>           instances_;    ///< Without gaps, removing moves the last one.
    std::vector<std::uint32_t>      owners_;       ///< Slot of each instance.
    std::vector<Slot>               slots_;
    std::vector<std::uint32_t>      free_slots_;

    std::unique_ptr<InstanceBuffer> buffer_;
    bool                            buffer_outdated_ {true};
    std::uint64_t                   revision_ {0};

    BoundingBox                     model_bounds_;
    BoundingBox                     world_bounds_;
    bool                            bounds_outdated_ {true};
};
