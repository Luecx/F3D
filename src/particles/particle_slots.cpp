#include "particle_slots.h"

#include <algorithm>
#include <cassert>

ParticleSlots::ParticleSlots(int capacity)
    : capacity_(capacity) {
    assert(capacity > 0);
}

ParticleSlots::Range ParticleSlots::take(float amount) {
    const float wanted = std::min(rest_ + std::max(amount, 0.0f), static_cast<float>(capacity_));
    const int   count  = static_cast<int>(wanted);
    rest_              = wanted - static_cast<float>(count);
    const Range range {next_, count};
    next_ = (next_ + count) % capacity_;
    return range;
}
