#pragma once

#include "car_input.h"
#include "car_state.h"
#include "track.h"

#include <cstddef>
#include <vector>

/** @brief Drives along the center line. Checks that a track can be finished and shows it in the demo mode. */
class Autopilot {
    public:
    /// @param skill How much of the possible speed it uses in curves, 1 is a lot.
    Autopilot(const Track& track, float skill);

    CarInput drive(const CarState& car);

    /// Has to be called after the car was put somewhere else.
    void     find(const CarState& car);

    /// How far the car is along the track.
    float    progress() const {
        return track_.path()[index_].distance;
    }

    private:
    const Track&       track_;
    std::vector<float> speeds_;    ///< The highest speed at each point of the path.
    std::size_t        index_ {0};
};
