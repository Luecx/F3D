#include "ghost.h"

#include "car_physics.h"

#include <algorithm>

namespace {

constexpr std::size_t STEPS_PER_POSE = 8;

}    // namespace

void Ghost::record(const Pose& pose) {
    if (steps_++ % STEPS_PER_POSE == 0) {
        poses_.push_back(pose);
    }
}

std::optional<Pose> Ghost::pose_at(double time) const {
    if (poses_.empty()) {
        return std::nullopt;
    }
    const double position = std::max(time, 0.0) / (static_cast<double>(CarPhysics::TIME_STEP) * STEPS_PER_POSE);
    const auto   index    = static_cast<std::size_t>(position);
    if (index + 1 >= poses_.size()) {
        return poses_.back();
    }
    const Pose& from = poses_[index];
    const Pose& to   = poses_[index + 1];
    if ((to.position - from.position).length() > 5.0f) {
        return from;    // put back to a checkpoint
    }
    return Pose::between(from, to, static_cast<float>(position - static_cast<double>(index)));
}

void Ghost::clear() {
    poses_.clear();
    steps_ = 0;
}
