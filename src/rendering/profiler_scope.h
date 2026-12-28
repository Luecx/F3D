#pragma once

#include "profiler.h"

/** @brief Measures everything from its creation to the end of the block. */
class ProfilerScope {
    public:
    ProfilerScope(Profiler& profiler, const char* name)
        : profiler_(profiler) {
        profiler_.begin(name);
    }
    ~ProfilerScope() {
        profiler_.end();
    }

    ProfilerScope(const ProfilerScope&)            = delete;
    ProfilerScope& operator=(const ProfilerScope&) = delete;

    private:
    Profiler& profiler_;
};
