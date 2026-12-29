#include "piece_shapes.h"

#include <cmath>

namespace {

constexpr float PI          = 3.14159265f;
constexpr float QUARTER     = PI / 2.0f;
constexpr float BANK_ANGLE  = 0.52f;
constexpr float SLOPE_ANGLE = 0.21f;
constexpr float JUMP_ANGLE  = 0.17f;

float           smooth(float t) {
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

/// Goes from one angle to the other without a sudden change of the direction.
PieceShape::Profile blend(float from, float to) {
    return [from, to](float t) { return from + (to - from) * smooth(t); };
}

/// @param angle Positive to the left. The wall stands on the outside.
PieceShape curve(float radius, float angle) {
    PieceShape shape;
    shape.length     = radius * std::abs(angle);
    shape.yaw        = [angle](float t) { return angle * t; };
    shape.left_wall  = angle < 0.0f;
    shape.right_wall = angle > 0.0f;
    return shape;
}

PieceShape banked_curve(float angle) {
    PieceShape shape = curve(48.0f, angle);
    shape.roll       = PieceShape::constant(angle > 0.0f ? BANK_ANGLE : -BANK_ANGLE);
    return shape;
}

PieceShape bank(float from, float to) {
    PieceShape shape;
    shape.length     = 28.0f;
    shape.roll       = blend(from, to);
    shape.left_wall  = from + to < 0.0f;
    shape.right_wall = from + to > 0.0f;
    return shape;
}

PieceShape slope(float from, float to) {
    PieceShape shape;
    shape.length = 26.0f;
    shape.pitch  = blend(from, to);
    return shape;
}

/// A drop-shaped loop. It is tighter at the top, so that the car is pressed on the road there, too.
PieceShape loop() {
    constexpr float TOP_RADIUS    = 11.0f;
    constexpr float BOTTOM_RADIUS = 21.0f;
    constexpr float SHIFT         = 17.0f;    // the exit has to pass the entry
    constexpr float HALF_RANGE    = (BOTTOM_RADIUS - TOP_RADIUS) / 2.0f;
    constexpr float MEAN_RADIUS   = (BOTTOM_RADIUS + TOP_RADIUS) / 2.0f;

    PieceShape shape;
    shape.length = 2.0f * PI * MEAN_RADIUS;
    shape.pitch  = [length = shape.length](float t) {
        // Length up to an angle: MEAN_RADIUS * angle + HALF_RANGE * sin(angle). Solved for the angle with Newton's method.
        float angle = 2.0f * PI * t;
        for (int i = 0; i < 12; ++i) {
            angle -= (MEAN_RADIUS * angle + HALF_RANGE * std::sin(angle) - length * t) / (MEAN_RADIUS + HALF_RANGE * std::cos(angle));
        }
        return angle;
    };
    shape.shift      = [](float t) { return SHIFT * smooth((t - 0.2f) / 0.6f); };
    shape.left_wall  = true;
    shape.right_wall = true;
    return shape;
}

}    // namespace

PieceShape shape_of(PieceKind kind) {
    switch (kind) {
        case PieceKind::Start: {
            PieceShape shape;
            shape.open_start = true;
            return shape;
        }
        case PieceKind::Runout: {
            PieceShape shape;
            shape.length     = 52.0f;
            shape.left_wall  = true;
            shape.right_wall = true;
            shape.open_end   = true;
            return shape;
        }
        case PieceKind::Straight:
        case PieceKind::Checkpoint:
        case PieceKind::Finish:
        case PieceKind::Boost: return PieceShape {};
        case PieceKind::CurveLeft: return curve(40.0f, QUARTER);
        case PieceKind::CurveRight: return curve(40.0f, -QUARTER);
        case PieceKind::WideCurveLeft: return curve(72.0f, QUARTER);
        case PieceKind::WideCurveRight: return curve(72.0f, -QUARTER);
        case PieceKind::BendLeft: return curve(60.0f, QUARTER / 2.0f);
        case PieceKind::BendRight: return curve(60.0f, -QUARTER / 2.0f);
        case PieceKind::BankLeftIn: return bank(0.0f, BANK_ANGLE);
        case PieceKind::BankedCurveLeft: return banked_curve(QUARTER);
        case PieceKind::BankLeftOut: return bank(BANK_ANGLE, 0.0f);
        case PieceKind::BankRightIn: return bank(0.0f, -BANK_ANGLE);
        case PieceKind::BankedCurveRight: return banked_curve(-QUARTER);
        case PieceKind::BankRightOut: return bank(-BANK_ANGLE, 0.0f);
        case PieceKind::UpIn: return slope(0.0f, SLOPE_ANGLE);
        case PieceKind::Up: return slope(SLOPE_ANGLE, SLOPE_ANGLE);
        case PieceKind::UpOut: return slope(SLOPE_ANGLE, 0.0f);
        case PieceKind::DownIn: return slope(0.0f, -SLOPE_ANGLE);
        case PieceKind::Down: return slope(-SLOPE_ANGLE, -SLOPE_ANGLE);
        case PieceKind::DownOut: return slope(-SLOPE_ANGLE, 0.0f);
        case PieceKind::Kicker: {
            PieceShape shape = slope(0.0f, JUMP_ANGLE);
            shape.open_end   = true;
            return shape;
        }
        case PieceKind::Gap: {
            PieceShape shape;
            shape.length   = 34.0f;
            shape.pitch    = [](float t) { return JUMP_ANGLE * (1.0f - 2.0f * t); };
            shape.has_road = false;
            return shape;
        }
        case PieceKind::Landing: {
            PieceShape shape = slope(-JUMP_ANGLE, 0.0f);
            shape.open_start = true;
            return shape;
        }
        case PieceKind::Loop: return loop();
    }
    return PieceShape {};
}
