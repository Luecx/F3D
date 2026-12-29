#pragma once

#include "pose.h"

#include <cstddef>
#include <optional>
#include <vector>

/** @brief Records how a car drives and plays it back. */
class Ghost {
    public:
    /// Has to be called in every physics step, only stores some of them.
    void                record(const Pose& pose);

    /// Where the car was at @p time seconds. Empty if there is no recording. Stays at the end once it is over.
    std::optional<Pose> pose_at(double time) const;

    void                clear();

    private:
    std::vector<Pose> poses_;
    std::size_t       steps_ {0};
};
