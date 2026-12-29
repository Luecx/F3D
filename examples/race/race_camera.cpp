#include "race_camera.h"

#include "camera/camera_controller.h"
#include "camera/perspective_camera.h"
#include "math/transformation.h"

#include <algorithm>
#include <cmath>
#include <limits>

RaceCamera::RaceCamera(ecs::ECS& ecs, const Landscape& landscape)
    : ecs_(ecs)
    , landscape_(landscape)
    , entity_(ecs.spawn(true)) {
    ecs[entity_].assign<Transformation>();
    ecs[entity_].assign<PerspectiveCamera>();
    ecs[entity_].assign<CameraController>();
    ecs[entity_].get<CameraController>()->show_frame_rate = false;    // key F, the corner belongs to the race
    set_mode(CameraMode::Chase);
}

void RaceCamera::update(const Pose& pose, const CarState& car, float delta) {
    if (mode_ == CameraMode::Free) {
        return;
    }
    const auto approach = [&](float rate) { return jump_ ? 1.0f : 1.0f - std::exp(-rate * delta); };

    // Between where the car looks and where it goes, so that a drift can be seen.
    const float speed   = car.velocity.length();
    Vec3f       ahead   = pose.forward();
    if (speed > 8.0f && car.speed() > 0.0f) {
        ahead = ahead + car.velocity.normalised() * std::min((speed - 8.0f) / 12.0f, 1.0f);
    }
    forward_ = (forward_ + (ahead.normalised() - forward_) * approach(9.0f)).normalised();
    // On the ground up belongs to the road, also upside down in a loop. In the air it slowly becomes vertical.
    const bool  grounded = car.grounded_wheels() > 0;
    const Vec3f above    = grounded ? pose.up() : Vec3f {0.0f, 1.0f, 0.0f};
    up_                  = up_ + (above - up_) * approach(grounded ? 8.0f : 2.0f);
    up_                  = up_.length() > 0.05f ? up_.normalised() : pose.up();
    speed_ += (speed - speed_) * approach(3.0f);
    jump_ = false;

    auto*       transform = ecs_[entity_].get<Transformation>();
    auto*       camera    = ecs_[entity_].get<PerspectiveCamera>();
    const float fast      = std::clamp(speed_ / 75.0f, 0.0f, 1.0f);
    if (mode_ == CameraMode::Hood) {
        const Vec3f eye = pose.to_world(Vec3f {0.0f, 0.62f, -0.55f});
        transform->set_look_at(eye, eye + pose.forward() * 10.0f - pose.up() * 0.6f, pose.up());
        camera->set_perspective(66.0f + 14.0f * fast, 0.15f, 1600.0f);
        return;
    }
    Vec3f eye = pose.position - forward_ * (5.6f + 0.9f * fast) + up_ * 2.0f;
    eye[1]    = std::max(eye[1], landscape_.height(eye[0], eye[2]) + 0.6f);
    transform->set_look_at(eye, pose.position + forward_ * 5.0f + up_ * 0.75f, up_);
    camera->set_perspective(56.0f + 22.0f * fast, 0.25f, 1600.0f);
}

void RaceCamera::switch_mode() {
    set_mode(mode_ == CameraMode::Chase ? CameraMode::Hood : (mode_ == CameraMode::Hood ? CameraMode::Free : CameraMode::Chase));
}

void RaceCamera::set_mode(CameraMode mode) {
    mode_            = mode;
    jump_            = true;
    auto* controller = ecs_[entity_].get<CameraController>();
    // The controller stays active for its other keys (X, F, O, P). Without speed it cannot move the camera, so the
    // same keys can steer the car.
    const bool free              = mode == CameraMode::Free;
    controller->move_speed       = free ? 40.0f : 0.0f;
    controller->look_speed       = free ? 90.0f : 0.0f;
    controller->look_sensitivity = free ? 0.15f : 0.0f;
    controller->log_interval     = std::numeric_limits<float>::infinity();
    controller->set_mode(CameraController::Mode::Fly);
}
