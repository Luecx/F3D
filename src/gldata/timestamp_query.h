#pragma once

#include "gl_data.h"

#include <cstdint>

/** @brief The time at which the GPU reaches a point in the command stream. */
class TimestampQuery : public GLData {
    public:
    TimestampQuery();

    // Nothing has to be bound to use it.
    void bind() const override {}
    void unbind() const override {}

    /// The GPU stores its time as soon as it has finished everything before this call.
    void record();

    /// Whether the GPU has got there. Never waits.
    bool available() const;

    /// Waits for the GPU unless the time is available().
    std::uint64_t nanoseconds() const;
};
