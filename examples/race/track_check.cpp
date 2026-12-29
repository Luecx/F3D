#include "track_check.h"

#include "autopilot.h"
#include "race.h"
#include "track_world.h"

#include <algorithm>
#include <cstdio>
#include <future>
#include <string>
#include <vector>

namespace {

constexpr double TIME_LIMIT = 240.0;

struct Result {
    bool        finished {false};
    std::string report;
};

std::string number(const char* format, double value) {
    char text[64];
    std::snprintf(text, sizeof(text), format, value);
    return text;
}

/// @param stop_at_checkpoints Continues from every checkpoint without any speed, like a player who made a mistake.
Result      drive(const Track& track, const Landscape& landscape, float skill, bool stop_at_checkpoints) {
    CollisionWorld world = create_collision_world(track, landscape);
    CarPhysics     car(world);
    Race           race(track, car);
    Autopilot      driver(track, skill);
    std::size_t    reached    = 0;
    float          top_speed  = 0.0f;
    double         slow_since = 0.0;

    Result         result;
    result.report = number("skill %.2f", static_cast<double>(skill)) + (stop_at_checkpoints ? " with stops:" : ":");
    while (race.state() != RaceState::Finished) {
        race.step(driver.drive(car.state()));
        top_speed = std::max(top_speed, car.state().speed());
        if (car.state().velocity.length() > 3.0f || race.state() == RaceState::Countdown) {
            slow_since = race.time();
        }
        if (race.time() - slow_since > 4.0 || race.time() > TIME_LIMIT || driver.progress() > track.length() - 1.0f) {
            const Vec3f& position = car.state().pose.position;
            result.report += number(" stuck after %.0f m", static_cast<double>(driver.progress())) + number(" of %.0f m", static_cast<double>(track.length()))
                             + number(" at (%.1f", static_cast<double>(position[0])) + number(", %.1f", static_cast<double>(position[1]))
                             + number(", %.1f)", static_cast<double>(position[2])) + number(", %.1f s", race.time());
            return result;
        }
        if (race.reached() > reached) {
            reached = race.reached();
            result.report += number(" %.2f", race.splits().back());
            if (stop_at_checkpoints && race.state() == RaceState::Driving) {
                race.respawn();
                driver.find(car.state());
            }
        }
    }
    result.finished = true;
    result.report += number(" s, top speed %.0f km/h", static_cast<double>(top_speed) * 3.6);
    return result;
}

}    // namespace

bool check_track(const Track& track, const Landscape& landscape) {
    // The runs do not depend on each other.
    std::vector<std::future<Result>> runs;
    for (const float skill : {1.0f, 0.8f, 0.6f, 0.4f}) {
        for (const bool stops : {false, true}) {
            runs.push_back(std::async(std::launch::async, [&track, &landscape, skill, stops] { return drive(track, landscape, skill, stops); }));
        }
    }
    bool finished = true;
    for (auto& run : runs) {
        const Result result = run.get();
        std::printf("%s\n", result.report.c_str());
        finished = finished && result.finished;
    }
    return finished;
}
