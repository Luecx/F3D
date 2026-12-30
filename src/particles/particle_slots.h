#pragma once

/**
 * @brief Distributes the places in a buffer to new particles, one after the other and from the start again.
 *
 * All particles live about as long, so the next place always belongs to the oldest one.
 */
class ParticleSlots {
    public:
    struct Range {
        int first {0};    ///< Continues at 0 behind the last slot.
        int count {0};
    };

    explicit ParticleSlots(int capacity);

    /// Places for new particles. The part behind the decimal point is kept for the next call.
    Range take(float amount);

    int   capacity() const {
        return capacity_;
    }

    /// The slot that is used next.
    int oldest() const {
        return next_;
    }

    private:
    int   capacity_;
    int   next_ {0};
    float rest_ {0.0f};
};
