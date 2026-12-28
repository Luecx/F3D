/**
 * @file camera_controller.cpp
 * @brief Implements the CameraController component helpers.
 */

#include "camera_controller.h"

CameraController::CameraController()
    : wireframe(false)
    , ambient_occlusion(true)
    , show_frame_rate(true)
    , show_profile(false)
    , move_speed(5.0f)
    , look_sensitivity(0.15f)
    , look_speed(90.0f)
    , log_interval(0.5f)
    , orbit_zoom_speed(5.0f)
    , orbit_distance(5.0f)
    , orbit_target {0.0f, 0.0f, 0.0f}
    , orbit_yaw(0.0f)
    , orbit_pitch(0.0f)
    , first_mouse(true)
    , last_mouse_x(0.0)
    , last_mouse_y(0.0)
    , log_timer(0.0f)
    , mode_toggle_pressed(false)
    , wireframe_key_pressed(false)
    , frame_rate_key_pressed(false)
    , ambient_occlusion_key_pressed(false)
    , profile_key_pressed(false)
    , active_(true)
    , mode_(Mode::Fly) {}

void CameraController::set_active(bool active) {
    active_ = active;
}

bool CameraController::active() const {
    return active_;
}

void CameraController::set_mode(Mode mode) {
    mode_ = mode;
}

CameraController::Mode CameraController::mode() const {
    return mode_;
}
