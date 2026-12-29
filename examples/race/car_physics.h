#pragma once

#include "car_input.h"
#include "car_state.h"
#include "collision_world.h"

/**
 * @brief Moves the car: a rigid body that stands on four springs.
 *
 * Tuned for fun and not for realism: strong gravity and brakes, a lot of grip, and help in the air. Has to be
 * called with a small and constant time step, so that the result does not depend on the frame rate.
 */
class CarPhysics {
    public:
    static constexpr float TIME_STEP = 1.0f / 240.0f;

    explicit CarPhysics(CollisionWorld& world)
        : world_(world) {}

    /// Puts the car on the road without any speed. @p road is a point on the surface.
    void            reset(const Pose& road);

    /// Continues with a state that was saved before.
    void            restore(const CarState& state) {
        state_ = state;
    }

    void            step(const CarInput& input);

    /// The largest angle of the front wheels in radians.
    static float    steering_limit(float speed);

    const CarState& state() const {
        return state_;
    }

    private:
    void            update_steering(const CarInput& input);
    void            drive_wheel(std::size_t index, const CarInput& input);
    void            touch_obstacles();
    void            fly(const CarInput& input);
    void            integrate();

    void            add_force(const Vec3f& force, const Vec3f& point);
    void            add_impulse(const Vec3f& impulse, const Vec3f& point);
    Vec3f           velocity_at(const Vec3f& point) const;
    Vec3f           turned_by_inertia(const Vec3f& torque) const;

    CollisionWorld& world_;
    CarState        state_;
    Vec3f           force_ {0.0f, 0.0f, 0.0f};    ///< Per unit of mass, the mass of the car is 1.
    Vec3f           torque_ {0.0f, 0.0f, 0.0f};
};
