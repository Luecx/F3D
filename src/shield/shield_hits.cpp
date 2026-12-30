#include "shield_hits.h"

#include <algorithm>

void ShieldHits::add(const Vec3f& position, float strength) {
    if (hits_.size() == MAX_HITS) {
        hits_.erase(hits_.begin());
    }
    hits_.push_back(Hit {position, strength, 0.0f});
}

void ShieldHits::advance(float seconds) {
    for (Hit& hit : hits_) {
        hit.age += seconds;
    }
    hits_.erase(std::remove_if(hits_.begin(), hits_.end(), [](const Hit& hit) { return hit.age >= LIFETIME; }), hits_.end());
}
