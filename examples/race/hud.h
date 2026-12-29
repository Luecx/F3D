#pragma once

#include "car_state.h"
#include "race.h"
#include "rendering/master_renderer.h"

#include <string>

/** @brief Draws time, speed, checkpoints and messages over the image. */
class Hud {
    public:
    explicit Hud(MasterRenderer& renderer)
        : renderer_(renderer) {}

    /// @param width,height Size of the window in pixels.
    void draw(const Race& race, const CarState& car, int width, int height, float delta);

    private:
    /// @param x,y Relative to the window, 0 to 1. @p anchor is the part of the text at this place, 0.5 is its center.
    void            add(const std::string& content, float x, float y, float anchor, float size, const Vec4f& color, bool boxed = true);

    void            draw_countdown(const Race& race);
    void            draw_split(const Race& race);
    void            draw_result(const Race& race);

    MasterRenderer& renderer_;
    float           width_ {1280.0f};
    float           height_ {720.0f};
    float           helpless_ {0.0f};    ///< How long the car has been standing or lying around.
};
