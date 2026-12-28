#pragma once

/** @brief Measures how many frames are drawn per second. Averages over a short time, so that the number is readable. */
class FrameRate {
    public:
    /// @param seconds Time since the last frame.
    void add_frame(double seconds) {
        seconds_ += seconds;
        ++frames_;
        if (seconds_ >= INTERVAL) {
            frame_time_ = seconds_ / frames_;
            seconds_    = 0.0;
            frames_     = 0;
        }
    }

    /// Average time per frame in seconds, 0 until the first measurement is complete.
    double frame_time() const {
        return frame_time_;
    }

    private:
    static constexpr double INTERVAL = 0.5;

    double                  seconds_ {0.0};
    int                     frames_ {0};
    double                  frame_time_ {0.0};
};
