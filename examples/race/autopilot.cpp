#include "autopilot.h"

#include "car_physics.h"
#include "car_shape.h"

#include <algorithm>
#include <cmath>
#include <limits>

Autopilot::Autopilot(const Track& track, float skill)
    : track_(track) {
    constexpr float SIDE_ACCELERATION = 34.0f;
    constexpr float BRAKING           = 20.0f;

    const auto&     path = track.path();
    speeds_.assign(path.size(), 90.0f);
    for (std::size_t i = 2; i + 2 < path.size(); ++i) {
        const Vec3f bend  = (path[i + 2].pose.forward() - path[i - 2].pose.forward()) / std::max(path[i + 2].distance - path[i - 2].distance, 0.1f);
        const float side  = bend.dot(path[i].pose.right());
        // Gravity helps in a banked curve.
        const float help  = std::max(-path[i].pose.right()[1] * 18.0f * (side > 0.0f ? 1.0f : -1.0f), 0.0f);
        const float curve = std::max(std::abs(side), 1e-4f);
        speeds_[i]        = std::min(speeds_[i], std::sqrt((SIDE_ACCELERATION + help) * skill / curve));
    }
    // Brake early enough for what comes.
    for (std::size_t i = path.size() - 1; i-- > 0;) {
        const float way = path[i + 1].distance - path[i].distance;
        speeds_[i]      = std::min(speeds_[i], std::sqrt(speeds_[i + 1] * speeds_[i + 1] + 2.0f * BRAKING * way));
    }
}

CarInput Autopilot::drive(const CarState& car) {
    const auto& path     = track_.path();
    const auto  distance = [&](std::size_t i) { return (path[i].pose.position - car.pose.position).length(); };
    while (index_ + 1 < path.size() && distance(index_ + 1) <= distance(index_)) {
        ++index_;
    }

    const float speed  = std::max(car.speed(), 0.0f);
    const float reach  = path[index_].distance + 6.0f + 0.28f * speed;
    std::size_t target = index_;
    while (target + 1 < path.size() && path[target].distance < reach) {
        ++target;
    }
    const Vec3f local = car.pose.to_local(path[target].pose.position);
    const float angle = std::atan2(-local[0], -local[2]);
    const float wheel = std::atan(2.0f * CarShape::WHEEL_BASE * std::sin(angle) / std::max(local.length(), 1.0f));

    CarInput    input;
    input.steering = std::clamp(wheel / CarPhysics::steering_limit(speed) * 1.15f, -1.0f, 1.0f);
    if (speed < speeds_[index_]) {
        input.throttle = 1.0f;
    } else if (speed > speeds_[index_] + 1.5f) {
        input.brake = 1.0f;
    }
    return input;
}

void Autopilot::find(const CarState& car) {
    float closest = std::numeric_limits<float>::infinity();
    for (std::size_t i = 0; i < track_.path().size(); ++i) {
        const float distance = (track_.path()[i].pose.position - car.pose.position).length();
        if (distance < closest) {
            closest = distance;
            index_  = i;
        }
    }
}
