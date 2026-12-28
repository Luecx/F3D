#pragma once

#include "../ecs/ecs.h"
#include "../math/mat.h"

#include <optional>

/** @brief What the active camera sees in this frame. */
struct CameraView {
    Mat4f view_projection = Mat4f::eye();
    Vec3f position {0.0f, 0.0f, 0.0f};

    /// Nothing if the entity does not exist or has no Transformation and camera component.
    static std::optional<CameraView> from_entity(ecs::ECS& ecs, ecs::EntityID camera, int width, int height);
};
