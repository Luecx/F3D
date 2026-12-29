#pragma once

#include "../gldata/timestamp_query.h"
#include "../resources/draw_count.h"
#include "profile_entry.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

/**
 * @brief Measures what the parts of a frame cost on the GPU and the CPU.
 *
 * The parts are marked with a ProfilerScope and may contain others. The results of the GPU are read some frames later,
 * so that measuring never waits for it. Costs nothing while it is disabled.
 */
class Profiler {
    public:
    /// Takes effect with the next frame. Disabling it forgets all results.
    void set_enabled(bool enabled);

    void begin_frame();
    void end_frame();

    /// Use a ProfilerScope instead of calling these directly.
    void begin(const char* name);
    void end();

    /// Adds draw calls to the current part and everything around it.
    void add(const DrawCount& count);

    /// Average over the last half second, in the order of drawing. Empty until the first results are complete.
    const std::vector<ProfileEntry>& entries() const {
        return entries_;
    }

    private:
    using Clock = std::chrono::steady_clock;

    static constexpr std::size_t NONE              = static_cast<std::size_t>(-1);
    static constexpr std::size_t FRAMES_IN_FLIGHT  = 5;
    static constexpr double      INTERVAL          = 0.5;    ///< In seconds, short enough to see changes and long enough to read.

    /// One use of a scope. Its queries are 2 * index and 2 * index + 1.
    struct Scope {
        std::string       path;    ///< Names of all scopes around it, separated by slashes.
        std::string       name;
        std::size_t       parent {NONE};
        int               depth {0};
        Clock::time_point start;
        double            cpu_milliseconds {0.0};
        DrawCount         draws;
    };

    struct Frame {
        std::vector<Scope>          scopes;
        std::vector<TimestampQuery> queries;    ///< Only grows and is used again.
        std::size_t                 last_query {0};
        bool                        waiting {false};
    };

    /// Sum over the frames of the current interval.
    struct Total {
        std::string  path;
        ProfileEntry sum;
    };

    void                                record(std::size_t query);
    void                                collect(const Frame& frame);
    ProfileEntry&                       total_of(const Scope& scope, const Frame& frame);
    void                                publish();

    bool                                enabled_ {false};
    bool                                recording_ {false};
    std::array<Frame, FRAMES_IN_FLIGHT> frames_;
    std::size_t                         current_frame_ {0};
    std::size_t                         current_scope_ {NONE};

    std::vector<Total>                  totals_;
    int                                 total_frames_ {0};
    Clock::time_point                   interval_start_;
    std::vector<ProfileEntry>           entries_;
};
