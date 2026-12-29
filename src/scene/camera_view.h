#pragma once

#include "../ecs/ecs.h"
#include "../math/mat.h"

#include <optional>

/** @brief What a camera sees in this frame. */
struct CameraView {
    Mat4f view_projection = Mat4f::eye();
    Vec3f position {0.0f, 0.0f, 0.0f};

    /// Nothing if the entity does not exist or has no Transformation and camera component.
    static std::optional<CameraView> from_entity(ecs::ECS& ecs, ecs::EntityID camera, int width, int height);

    /// The view out of the exit of a portal for someone who looks at it from @p viewer. The image covers exactly the
    /// opening. Nothing if the entity has no Portal and Transformation or if there is no exit.
    static std::optional<CameraView> through_portal(ecs::ECS& ecs, ecs::EntityID portal, const Vec3f& viewer);
};
