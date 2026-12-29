#pragma once

#include "camera_mode.h"
#include "car_state.h"
#include "ecs/ecs.h"
#include "landscape.h"

/** @brief Follows the car. Owns the camera entity. */
class RaceCamera {
    public:
    RaceCamera(ecs::ECS& ecs, const Landscape& landscape);

    /// @param pose Where the car is drawn, @p car gives its speed.
    void          update(const Pose& pose, const CarState& car, float delta);

    /// The next update() does not move smoothly from the last place.
    void          jump() {
        jump_ = true;
    }

    void          switch_mode();
    CameraMode    mode() const {
        return mode_;
    }
    ecs::EntityID entity() const {
        return entity_;
    }

    private:
    void             set_mode(CameraMode mode);

    ecs::ECS&        ecs_;
    const Landscape& landscape_;
    ecs::EntityID    entity_;
    CameraMode       mode_ {CameraMode::Chase};
    bool             jump_ {true};
    Vec3f            forward_ {0.0f, 0.0f, -1.0f};
    Vec3f            up_ {0.0f, 1.0f, 0.0f};
    float            speed_ {0.0f};
};
