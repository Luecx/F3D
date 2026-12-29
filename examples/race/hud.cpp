#include "hud.h"

#include "medals.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

const Vec4f WHITE {1.0f, 1.0f, 1.0f, 1.0f};
const Vec4f SOFT {0.82f, 0.86f, 0.92f, 1.0f};
const Vec4f YELLOW {1.0f, 0.82f, 0.20f, 1.0f};
const Vec4f GREEN {0.35f, 0.95f, 0.45f, 1.0f};
const Vec4f RED {1.0f, 0.42f, 0.36f, 1.0f};
const Vec4f BOX {0.02f, 0.03f, 0.05f, 0.55f};

/// Number of characters, not bytes, of the longest line.
std::size_t columns(const std::string& text) {
    std::size_t longest = 0;
    std::size_t current = 0;
    for (const char character : text) {
        if (character == '\n') {
            current = 0;
        } else if ((static_cast<unsigned char>(character) & 0xC0) != 0x80) {
            longest = std::max(longest, ++current);
        }
    }
    return longest;
}

std::string signed_time(double difference) {
    char text[32];
    std::snprintf(text, sizeof(text), "%+.2f", difference);
    return text;
}

}    // namespace

void Hud::draw(const Race& race, const CarState& car, int width, int height, float delta) {
    width_  = static_cast<float>(width);
    height_ = static_cast<float>(height);

    add(" " + format_time(race.time()) + " ", 0.5f, 0.92f, 0.5f, 0.060f, WHITE);
    char speed[24];
    std::snprintf(speed, sizeof(speed), " %3.0f km/h ", static_cast<double>(std::abs(car.speed())) * 3.6);
    add(speed, 0.985f, 0.92f, 1.0f, 0.060f, car.boost_time > 0.0f ? YELLOW : WHITE);

    const std::size_t checkpoints = race.required() - 1;
    add(" Checkpoint " + std::to_string(std::min(race.reached(), checkpoints)) + "/" + std::to_string(checkpoints) + " ", 0.015f, 0.935f, 0.0f, 0.036f, SOFT);
    if (const auto best = race.best_time()) {
        add(" Bestzeit " + format_time(*best) + " ", 0.985f, 0.025f, 1.0f, 0.036f, SOFT);
    }

    draw_split(race);
    if (race.state() == RaceState::Countdown) {
        draw_countdown(race);
    } else if (race.state() == RaceState::Finished) {
        draw_result(race);
    } else if (race.time() < 0.8) {
        add("LOS!", 0.5f, 0.30f, 0.5f, 0.16f, GREEN, false);
    }

    const bool stands = race.state() == RaceState::Driving && race.time() > 3.0 && car.velocity.length() < 3.0f;
    const bool lies   = race.state() == RaceState::Driving && car.pose.up()[1] < 0.3f && car.grounded_wheels() == 0;
    helpless_         = stands || lies ? helpless_ + delta : 0.0f;
    if (helpless_ > 1.5f) {
        add(" Enter: zum letzten Checkpoint   R: Neustart ", 0.5f, 0.22f, 0.5f, 0.040f, YELLOW);
    }
}

void Hud::draw_countdown(const Race& race) {
    add(std::to_string(static_cast<int>(std::ceil(race.countdown()))), 0.5f, 0.26f, 0.5f, 0.20f, YELLOW, false);
    add(" Pfeiltasten oder WASD: fahren      Leertaste: bremsen und driften \n"
        " Enter: zum letzten Checkpoint      R: Neustart      C: Kamera     ",
        0.5f,
        0.75f,
        0.5f,
        0.034f,
        SOFT);
}

void Hud::draw_split(const Race& race) {
    constexpr double DURATION = 2.5;
    if (race.state() != RaceState::Driving || race.reached() == 0 || race.time() > race.splits().back() + DURATION) {
        return;
    }
    add(" " + format_time(race.splits().back()) + " ", 0.5f, 0.20f, 0.5f, 0.055f, WHITE);
    if (const auto difference = race.last_difference()) {
        add(" " + signed_time(*difference) + " ", 0.5f, 0.262f, 0.5f, 0.050f, *difference <= 0.0 ? GREEN : RED);
    }
}

void Hud::draw_result(const Race& race) {
    const std::string medal = medal_for(race.time());
    add("ZIEL", 0.5f, 0.12f, 0.5f, 0.13f, YELLOW, false);
    add(" " + format_time(race.time()) + " ", 0.5f, 0.27f, 0.5f, 0.10f, WHITE);
    if (const auto difference = race.last_difference()) {
        add(" " + signed_time(*difference) + (race.is_new_best() ? "  Neue Bestzeit! " : " "), 0.5f, 0.38f, 0.5f, 0.045f, *difference <= 0.0 ? GREEN : RED);
    }
    add(medal.empty() ? " Noch keine Medaille " : " Medaille: " + medal + " ", 0.5f, 0.44f, 0.5f, 0.050f, medal.empty() ? SOFT : YELLOW);
    add(medal_table(), 0.5f, 0.52f, 0.5f, 0.036f, SOFT);
    add(" R: noch einmal, gegen den Geist deiner Bestzeit ", 0.5f, 0.66f, 0.5f, 0.036f, SOFT);
}

void Hud::add(const std::string& content, float x, float y, float anchor, float size, const Vec4f& color, bool boxed) {
    Text text;
    text.content          = content;
    text.size             = size * height_;
    const float text_width = static_cast<float>(columns(content)) * text.size * 0.5f;
    text.position         = Vec2f {x * width_ - anchor * text_width, y * height_};
    text.color            = color;
    if (boxed) {
        text.background = BOX;
    } else {
        // A shadow keeps large letters readable in front of the sky.
        Text shadow       = text;
        shadow.color      = Vec4f {0.0f, 0.0f, 0.0f, 0.6f};
        shadow.position   = text.position + Vec2f {text.size * 0.03f, text.size * 0.03f};
        renderer_.draw_text(shadow);
    }
    renderer_.draw_text(text);
}
