#pragma once

#include <cstdint>
#include <limits>

/** @brief Names an instance. Stays valid until that instance is removed and never refers to another one. */
struct InstanceId {
    std::uint32_t index      = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t generation = 0;

    bool          operator==(const InstanceId& other) const {
        return index == other.index && generation == other.generation;
    }
    bool operator!=(const InstanceId& other) const {
        return !(*this == other);
    }
};
