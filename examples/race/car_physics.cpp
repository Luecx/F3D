#include "car_physics.h"

#include "car_shape.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float DT               = CarPhysics::TIME_STEP;
constexpr float GRAVITY          = 18.0f;
constexpr float SPRING           = 85.0f;    // per wheel
constexpr float SPRING_PROGRESS  = 2.5f;     // how much harder a spring is at its stop
constexpr float DAMPER           = 6.5f;
constexpr float DOWNFORCE        = 0.0032f;
constexpr float FRONT_GRIP       = 1.65f;
constexpr float REAR_GRIP        = 1.80f;
constexpr float SIDE_STIFFNESS   = 7.0f;
constexpr float ENGINE           = 17.0f;
constexpr float TOP_SPEED        = 74.0f;
constexpr float TOP_SPEED_GRASS  = 26.0f;
constexpr float REVERSE_SPEED    = 14.0f;
constexpr float BRAKE            = 30.0f;
constexpr float ROLLING          = 1.6f;
constexpr float BOOST            = 26.0f;
constexpr float BOOST_TOP_SPEED  = 88.0f;
constexpr float BOOST_DURATION   = 0.55f;
constexpr float MAX_STEERING     = 0.55f;

// Moments of inertia per unit of mass around the right, up and back axis
constexpr float INERTIA_X = 1.7f;
constexpr float INERTIA_Y = 1.8f;
constexpr float INERTIA_Z = 0.8f;

/// The body as spheres: x, y, z, radius
constexpr float BODY[][4] = {{-0.72f, 0.10f, -1.95f, 0.30f},
                             {0.72f, 0.10f, -1.95f, 0.30f},
                             {-0.74f, 0.10f, -0.70f, 0.30f},
                             {0.74f, 0.10f, -0.70f, 0.30f},
                             {-0.74f, 0.10f, 0.60f, 0.30f},
                             {0.74f, 0.10f, 0.60f, 0.30f},
                             {-0.72f, 0.12f, 1.85f, 0.30f},
                             {0.72f, 0.12f, 1.85f, 0.30f},
                             {0.0f, 0.45f, 0.20f, 0.35f}};

Vec3f           rejected(const Vec3f& vector, const Vec3f& normal) {
    return vector - normal * vector.dot(normal);
}

}    // namespace

void CarPhysics::reset(const Pose& road) {
    constexpr float HEIGHT = 0.52f;    // where the springs carry the car

    state_                 = CarState {};
    state_.pose            = road;
    state_.pose.position   = road.to_world(Vec3f {0.0f, HEIGHT, 0.0f});
}

void CarPhysics::step(const CarInput& input) {
    force_  = Vec3f {0.0f, -GRAVITY, 0.0f};
    torque_ = Vec3f {0.0f, 0.0f, 0.0f};
    world_.focus(state_.pose.position, 3.2f);

    update_steering(input);
    for (std::size_t i = 0; i < state_.wheels.size(); ++i) {
        drive_wheel(i, input);
    }
    state_.boost_time = std::max(state_.boost_time - DT, 0.0f);
    if (state_.grounded_wheels() >= 2) {
        const float speed = state_.velocity.length();
        force_ -= state_.pose.up() * (DOWNFORCE * speed * speed);
    } else if (state_.grounded_wheels() == 0) {
        fly(input);
    }
    integrate();
    touch_obstacles();
}

void CarPhysics::update_steering(const CarInput& input) {
    // Slower when turning in than when letting go. This makes a keyboard precise enough.
    const float speed  = std::abs(state_.speed());
    const bool  return_to_middle = std::abs(input.steering) < std::abs(state_.steering) || input.steering * state_.steering < 0.0f;
    const float rate   = return_to_middle ? 9.0f : 5.0f;
    state_.steering += std::clamp(input.steering - state_.steering, -rate * DT, rate * DT);

    const float limit         = steering_limit(speed);
    // In a drift the front wheels follow the direction of travel on their own. Without this help the car would spin.
    float       follow        = 0.0f;
    if (state_.speed() > 6.0f) {
        const float slip = std::atan2(-state_.velocity.dot(state_.pose.right()), state_.speed());
        follow           = std::clamp(slip * 0.7f, -0.5f, 0.5f);
    }
    state_.wheels[0].steering = std::clamp(state_.steering * limit + follow, -0.7f, 0.7f);
    state_.wheels[1].steering = state_.wheels[0].steering;
}

float CarPhysics::steering_limit(float speed) {
    // At high speed a small angle already uses all of the grip.
    const float grip = FRONT_GRIP * (GRAVITY + DOWNFORCE * speed * speed);
    return std::min(MAX_STEERING, 1.15f * CarShape::WHEEL_BASE * grip / std::max(speed * speed, 1.0f) + 0.035f);
}

void CarPhysics::drive_wheel(std::size_t index, const CarInput& input) {
    WheelState& wheel     = state_.wheels[index];
    const bool  front     = index < 2;
    const Vec3f up        = state_.pose.up();
    const Vec3f mount     = state_.pose.to_world(CarShape::mounts()[index]);
    const auto  hit       = world_.cast_ray(mount, -up, CarShape::TRAVEL + CarShape::WHEEL_RADIUS);

    const float speed     = state_.speed();
    wheel.rotation        = std::fmod(wheel.rotation + speed / CarShape::WHEEL_RADIUS * DT, 6.2831853f);
    wheel.grounded        = hit && hit->normal.dot(up) > 0.35f;
    wheel.sliding         = false;
    if (!wheel.grounded) {
        wheel.compression = std::max(wheel.compression - 2.0f * DT, 0.0f);
        return;
    }
    wheel.surface = hit->surface;
    if (hit->surface == Surface::Boost) {
        state_.boost_time = BOOST_DURATION;
    }

    const Vec3f normal   = hit->normal;
    const Vec3f contact  = mount - up * hit->distance;
    const float pressed  = CarShape::TRAVEL + CarShape::WHEEL_RADIUS - hit->distance;
    wheel.compression    = std::min(pressed, CarShape::TRAVEL);

    // Spring and damper
    const float closing  = -velocity_at(contact).dot(normal);
    const float relative = wheel.compression / CarShape::TRAVEL;
    const float load     = std::max(SPRING * wheel.compression * (1.0f + SPRING_PROGRESS * relative * relative) + DAMPER * closing, 0.0f);
    add_force(normal * load, contact);
    if (pressed > CarShape::TRAVEL && closing > 0.0f) {
        add_impulse(normal * (closing * 0.25f), contact);    // the spring hits its stop
    }

    // Tyres. Their forces attack close to the height of the center of mass, otherwise the car would roll over.
    const Vec3f grip_point = contact + up * ((state_.pose.position - contact).dot(up) * 0.85f);
    const Vec3f ahead      = rejected(state_.pose.forward() * std::cos(wheel.steering) - state_.pose.right() * std::sin(wheel.steering), normal).normalised();
    const Vec3f side       = ahead.cross(normal);
    const Vec3f velocity   = velocity_at(contact);
    const bool  grass      = hit->surface == Surface::Grass;
    const bool  braking    = input.brake > 0.0f && speed > 0.5f;

    float       grip       = (front ? FRONT_GRIP : REAR_GRIP) * (grass ? 0.55f : 1.0f);
    if (braking && !front) {
        grip *= 1.0f - 0.30f * input.brake * std::min(std::abs(state_.steering) * 1.5f, 1.0f);    // starts a drift
    }
    const float limit    = grip * load;
    const float sideways = velocity.dot(side) * SIDE_STIFFNESS;
    wheel.sliding        = std::abs(sideways) > limit * 1.3f && std::abs(speed) > 8.0f;
    add_force(side * -std::clamp(sideways, -limit, limit), grip_point);

    float drive = 0.0f;
    if (input.throttle > 0.0f && !braking) {
        const float top = grass ? TOP_SPEED_GRASS : TOP_SPEED;
        drive += input.throttle * (speed < 0.0f ? BRAKE : std::max(ENGINE * (1.0f - speed / top), 0.0f));
    }
    if (state_.boost_time > 0.0f && speed < BOOST_TOP_SPEED) {
        drive += BOOST;
    }
    if (braking) {
        drive -= input.brake * BRAKE * (grass ? 0.6f : 1.0f);
    } else if (input.brake > 0.0f && input.throttle <= 0.0f) {
        drive -= input.brake * ENGINE * 0.7f * std::max(1.0f + speed / REVERSE_SPEED, 0.0f);
    }
    // Rolls to a stop, but never backwards because of it
    float resistance = grass && speed > TOP_SPEED_GRASS ? 14.0f : (input.throttle > 0.0f || input.brake > 0.0f ? 0.0f : ROLLING + 0.02f * std::abs(speed));
    drive -= std::clamp(speed / DT, -resistance, resistance);
    add_force(ahead * (drive * 0.25f), grip_point);
}

void CarPhysics::fly(const CarInput& input) {
    // Turns slowly until it is upright and looks where it flies, so that a normal jump ends on the wheels.
    const Vec3f up      = state_.pose.up();
    const Vec3f forward = state_.pose.forward();
    Vec3f       turn    = up.cross(Vec3f {0.0f, 1.0f, 0.0f}) * 1.2f;
    if (state_.velocity.length() > 12.0f) {
        const Vec3f course = state_.velocity.normalised();
        turn += state_.pose.right() * (forward.cross(course).dot(state_.pose.right()) * 5.0f);
    }
    turn += up * (input.steering * 1.2f);
    torque_ += turn - state_.angular_velocity * (input.brake > 0.0f ? 6.0f : 1.4f);
}

void CarPhysics::touch_obstacles() {
    constexpr float FRICTION = 0.12f;
    constexpr float BOUNCE   = 0.15f;

    for (const auto& sphere : BODY) {
        const float radius = sphere[3];
        for (const SphereContact& contact : world_.touch_sphere(state_.pose.to_world(Vec3f {sphere[0], sphere[1], sphere[2]}), radius)) {
            const Vec3f point = state_.pose.to_world(Vec3f {sphere[0], sphere[1], sphere[2]}) - contact.normal * radius;
            state_.pose.position += contact.normal * (contact.depth * 0.5f);

            const Vec3f velocity = velocity_at(point);
            const float closing  = -velocity.dot(contact.normal);
            if (closing <= 0.0f) {
                continue;
            }
            // A wall turns the car less than in reality, so that a small mistake does not end the run.
            const Vec3f arm      = (point - state_.pose.position) * 0.45f;
            const Vec3f turn     = turned_by_inertia(arm.cross(contact.normal)).cross(arm);
            const float impulse  = (1.0f + BOUNCE) * closing / (1.0f + turn.dot(contact.normal));
            const Vec3f sliding  = rejected(velocity, contact.normal);
            const float slide    = sliding.length();
            Vec3f       total    = contact.normal * impulse;
            if (slide > 0.01f) {
                total -= sliding * (std::min(FRICTION * impulse, slide * 0.5f) / slide);
            }
            add_impulse(total, state_.pose.position + arm);
        }
    }
}

void CarPhysics::integrate() {
    state_.velocity += force_ * DT;
    state_.angular_velocity += turned_by_inertia(torque_) * DT;
    state_.angular_velocity *= 1.0f - 0.6f * DT;
    state_.pose.position += state_.velocity * DT;

    const Vec3f turn = state_.angular_velocity * DT;
    state_.pose      = Pose::looking(state_.pose.position, state_.pose.forward() + turn.cross(state_.pose.forward()), state_.pose.up() + turn.cross(state_.pose.up()));
}

void CarPhysics::add_force(const Vec3f& force, const Vec3f& point) {
    force_ += force;
    torque_ += (point - state_.pose.position).cross(force);
}

void CarPhysics::add_impulse(const Vec3f& impulse, const Vec3f& point) {
    state_.velocity += impulse;
    state_.angular_velocity += turned_by_inertia((point - state_.pose.position).cross(impulse));
}

Vec3f CarPhysics::velocity_at(const Vec3f& point) const {
    return state_.velocity + state_.angular_velocity.cross(point - state_.pose.position);
}

Vec3f CarPhysics::turned_by_inertia(const Vec3f& torque) const {
    const Pose& pose = state_.pose;
    const Vec3f back = -pose.forward();
    return pose.right() * (torque.dot(pose.right()) / INERTIA_X) + pose.up() * (torque.dot(pose.up()) / INERTIA_Y) + back * (torque.dot(back) / INERTIA_Z);
}
