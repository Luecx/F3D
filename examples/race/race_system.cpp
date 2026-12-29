#include "race_system.h"

#include "car_shape.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdio>

RaceSystem::RaceSystem(MasterRenderer& renderer, GLFWwindow* window, RaceScene& scene, const Track& track, CollisionWorld& world, const Landscape& landscape, bool demo)
    : window_(window)
    , scene_(scene)
    , demo_(demo)
    , track_(track)
    , car_(world)
    , race_(track, car_)
    , keys_(window)
    , car_view_(scene.create_car())
    , ghost_view_(scene.create_ghost())
    , camera_(renderer.ecs(), landscape)
    , hud_(renderer)
    , before_(car_.state()) {
    renderer.set_active_camera(camera_.entity());
    restart();
    show(0.0f);
}

void RaceSystem::process(ecs::ECS*, double delta) {
    advance(delta);
    draw_texts(static_cast<float>(delta));
}

void RaceSystem::advance(double delta) {
    // After a long pause, e.g. while loading, the game goes on slowly instead of jumping ahead.
    constexpr double MAX_DELTA = 0.15;

    handle_keys();
    waiting_ += std::min(delta, MAX_DELTA);
    while (waiting_ >= static_cast<double>(CarPhysics::TIME_STEP)) {
        waiting_ -= static_cast<double>(CarPhysics::TIME_STEP);
        step();
    }
    show(static_cast<float>(delta));
}

void RaceSystem::handle_keys() {
    keys_.update();
    if (keys_.restart()) {
        restart();
    }
    if (keys_.respawn()) {
        race_.respawn();
        if (autopilot_) {
            autopilot_->find(car_.state());
        }
    }
    if (keys_.switch_camera()) {
        camera_.switch_mode();
    }
}

void RaceSystem::restart() {
    race_.restart();
    rest_ = 0.0;
    if (demo_) {
        // Every second run is faster, so that it overtakes the ghost.
        autopilot_.emplace(track_, demo_runs_++ % 2 == 0 ? 0.6f : 0.95f);
    }
}

void RaceSystem::step() {
    constexpr double REST = 6.0;
    if (demo_ && race_.state() == RaceState::Finished) {
        rest_ += static_cast<double>(CarPhysics::TIME_STEP);
        if (rest_ > REST) {
            restart();
        }
    }

    before_ = car_.state();
    CarInput input;
    if (demo_) {
        input = autopilot_->drive(car_.state());
    } else if (camera_.mode() != CameraMode::Free) {
        input = keys_.input();
    }
    const RaceState state = race_.state();
    race_.step(input);
    if (state != RaceState::Finished && race_.state() == RaceState::Finished) {
        std::printf("Finished in %.2f s\n", race_.time());
        std::fflush(stdout);
    }
}

void RaceSystem::show(float delta) {
    if (race_.teleports() != teleports_) {
        teleports_ = race_.teleports();
        before_    = car_.state();
        camera_.jump();
    }
    const CarState& now  = car_.state();
    const float     part = static_cast<float>(waiting_ / static_cast<double>(CarPhysics::TIME_STEP));
    const Pose      pose = Pose::between(before_.pose, now.pose, part);
    car_view_.show(pose, now.wheels);

    // Two cars in the same place would only flicker.
    const auto ghost = race_.ghost_pose();
    if (ghost && (ghost->position - pose.position).length() > 1.5f) {
        std::array<WheelState, 4> wheels;
        for (WheelState& wheel : wheels) {
            wheel.compression = 0.05f;
        }
        ghost_view_.show(*ghost, wheels);
    } else {
        ghost_view_.hide();
    }

    camera_.update(pose, now, delta);
    scene_.move_shadows(pose.position + now.pose.forward() * 40.0f);
}

void RaceSystem::draw_texts(float delta) {
    int width  = 0;
    int height = 0;
    glfwGetFramebufferSize(window_, &width, &height);
    if (width > 0 && height > 0) {
        hud_.draw(race_, car_.state(), width, height, delta);
    }
}
