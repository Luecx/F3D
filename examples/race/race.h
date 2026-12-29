#pragma once

#include "car_input.h"
#include "car_physics.h"
#include "ghost.h"
#include "race_state.h"
#include "track.h"

#include <cstddef>
#include <optional>
#include <vector>

/**
 * @brief The rules: countdown, checkpoints in order, finish, times and the best run.
 *
 * Counts time in physics steps, so the same driving always gives the same time.
 */
class Race {
    public:
    static constexpr double COUNTDOWN = 3.0;

    Race(const Track& track, CarPhysics& car);

    /// Moves everything by CarPhysics::TIME_STEP.
    void      step(const CarInput& input);

    /// Back to the start with a new countdown.
    void      restart();

    /// Back to the last checkpoint, the time goes on.
    void      respawn();

    RaceState state() const {
        return state_;
    }
    double time() const;

    /// Seconds until the start, 0 afterwards.
    double countdown() const;

    /// Checkpoints and finish that were reached in this run.
    std::size_t reached() const {
        return splits_.size();
    }
    /// All that have to be reached.
    std::size_t required() const {
        return track_.gates().size() - 1;
    }

    /// Time at every checkpoint of this run.
    const std::vector<double>& splits() const {
        return splits_;
    }

    /// Difference to the best run at the last checkpoint. Empty if there is nothing to compare.
    std::optional<double> last_difference() const {
        return difference_;
    }
    std::optional<double> best_time() const;

    /// True if this run is over and was faster than all before.
    bool                  is_new_best() const {
        return new_best_;
    }

    /// Counts how often the car was put somewhere else. Cameras must not move smoothly then.
    int teleports() const {
        return teleports_;
    }
    int respawns() const {
        return respawns_;
    }

    /// The best run at the same time as now.
    std::optional<Pose> ghost_pose() const;

    private:
    void                  pass_gate();

    const Track&          track_;
    CarPhysics&           car_;
    RaceState             state_ {RaceState::Countdown};
    long                  steps_ {0};    ///< Since the start of the run, negative during the countdown.
    std::vector<double>   splits_;
    std::vector<double>   best_splits_;
    std::optional<double> difference_;
    bool                  new_best_ {false};
    int                   teleports_ {0};
    int                   respawns_ {0};
    Ghost                 recording_;
    Ghost                 best_ghost_;
};
