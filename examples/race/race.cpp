#include "race.h"

#include <algorithm>
#include <cmath>

Race::Race(const Track& track, CarPhysics& car)
    : track_(track)
    , car_(car) {
    restart();
}

void Race::step(const CarInput& input) {
    if (state_ == RaceState::Countdown) {
        car_.step(CarInput {});    // the car settles on its springs
        if (++steps_ >= 0) {
            state_ = RaceState::Driving;
        }
        return;
    }

    const Vec3f before = car_.state().pose.position;
    if (state_ == RaceState::Finished) {
        car_.step(CarInput {0.0f, car_.state().speed() > 1.0f ? 1.0f : 0.0f, input.steering});    // rolls out
        return;
    }
    recording_.record(car_.state().pose);
    car_.step(input);
    ++steps_;
    if (track_.gates()[splits_.size() + 1].passed(before, car_.state().pose.position)) {
        pass_gate();
    }
}

void Race::restart() {
    state_ = RaceState::Countdown;
    steps_ = -std::lround(COUNTDOWN / static_cast<double>(CarPhysics::TIME_STEP));
    splits_.clear();
    difference_.reset();
    recording_.clear();
    new_best_ = false;
    respawns_ = 0;
    ++teleports_;
    // The front of the car stands behind the line.
    Pose pose     = track_.gates().front().pose;
    pose.position = pose.to_world(Vec3f {0.0f, 0.0f, 3.2f});
    car_.reset(pose);
}

void Race::respawn() {
    if (state_ != RaceState::Driving) {
        return;
    }
    if (splits_.empty()) {
        restart();
        return;
    }
    car_.reset(track_.gates()[splits_.size()].pose);
    ++teleports_;
    ++respawns_;
}

double Race::time() const {
    if (state_ == RaceState::Finished) {
        return splits_.back();
    }
    return static_cast<double>(std::max(steps_, 0L)) * static_cast<double>(CarPhysics::TIME_STEP);
}

double Race::countdown() const {
    return static_cast<double>(std::max(-steps_, 0L)) * static_cast<double>(CarPhysics::TIME_STEP);
}

std::optional<double> Race::best_time() const {
    return best_splits_.empty() ? std::nullopt : std::optional<double>(best_splits_.back());
}

std::optional<Pose> Race::ghost_pose() const {
    return state_ == RaceState::Countdown ? std::nullopt : best_ghost_.pose_at(static_cast<double>(steps_) * static_cast<double>(CarPhysics::TIME_STEP));
}

void Race::pass_gate() {
    const double now = time();
    if (best_splits_.empty()) {
        difference_.reset();
    } else {
        difference_ = now - best_splits_[splits_.size()];
    }
    splits_.push_back(now);
    if (splits_.size() < required()) {
        return;
    }
    state_ = RaceState::Finished;
    if (best_splits_.empty() || now < best_splits_.back()) {
        best_splits_ = splits_;
        best_ghost_  = recording_;
        new_best_    = true;
    }
}
