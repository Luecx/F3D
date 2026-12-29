#include "profiler.h"

#include <algorithm>
#include <cassert>

void Profiler::set_enabled(bool enabled) {
    assert(!recording_);
    if (enabled == enabled_) {
        return;
    }
    enabled_ = enabled;
    for (Frame& frame : frames_) {
        frame.waiting = false;
    }
    totals_.clear();
    total_frames_ = 0;
    entries_.clear();
    interval_start_ = Clock::now();
}

void Profiler::begin_frame() {
    if (!enabled_) {
        return;
    }
    Frame& frame = frames_[current_frame_];
    if (frame.waiting) {
        if (!frame.queries[frame.last_query].available()) {
            return;    // The GPU is far behind. This frame is not measured instead of waiting.
        }
        collect(frame);
    }
    frame.scopes.clear();
    frame.waiting = false;
    recording_    = true;
    begin("Frame");
}

void Profiler::end_frame() {
    if (!recording_) {
        return;
    }
    end();
    assert(current_scope_ == NONE);
    frames_[current_frame_].waiting = true;
    current_frame_                  = (current_frame_ + 1) % FRAMES_IN_FLIGHT;
    recording_                      = false;
}

void Profiler::begin(const char* name) {
    if (!recording_) {
        return;
    }
    Frame& frame = frames_[current_frame_];
    Scope  scope;
    scope.name   = name;
    scope.path   = name;
    scope.parent = current_scope_;
    if (current_scope_ != NONE) {
        const Scope& parent = frame.scopes[current_scope_];
        scope.path          = parent.path + '/' + name;
        scope.depth         = parent.depth + 1;
    }
    scope.start    = Clock::now();
    current_scope_ = frame.scopes.size();
    frame.scopes.push_back(std::move(scope));
    record(2 * current_scope_);
}

void Profiler::end() {
    if (!recording_) {
        return;
    }
    assert(current_scope_ != NONE);
    record(2 * current_scope_ + 1);
    Scope& scope           = frames_[current_frame_].scopes[current_scope_];
    scope.cpu_milliseconds = std::chrono::duration<double, std::milli>(Clock::now() - scope.start).count();
    current_scope_         = scope.parent;
}

void Profiler::add(const DrawCount& count) {
    if (!recording_) {
        return;
    }
    auto& scopes = frames_[current_frame_].scopes;
    for (std::size_t i = current_scope_; i != NONE; i = scopes[i].parent) {
        scopes[i].draws += count;
    }
}

void Profiler::record(std::size_t query) {
    Frame& frame = frames_[current_frame_];
    while (frame.queries.size() <= query) {
        frame.queries.emplace_back();
    }
    frame.queries[query].record();
    frame.last_query = query;
}

void Profiler::collect(const Frame& frame) {
    for (std::size_t i = 0; i < frame.scopes.size(); ++i) {
        const Scope&        scope = frame.scopes[i];
        const std::uint64_t start = frame.queries[2 * i].nanoseconds();
        const std::uint64_t end   = frame.queries[2 * i + 1].nanoseconds();
        ProfileEntry&       total = total_of(scope, frame);
        total.gpu_milliseconds += end > start ? static_cast<double>(end - start) * 1e-6 : 0.0;
        total.cpu_milliseconds += scope.cpu_milliseconds;
        total.draw_calls += scope.draws.draw_calls;
        total.triangles += static_cast<double>(scope.draws.triangles);
    }
    ++total_frames_;
    if (std::chrono::duration<double>(Clock::now() - interval_start_).count() >= INTERVAL) {
        publish();
    }
}

ProfileEntry& Profiler::total_of(const Scope& scope, const Frame& frame) {
    const auto same_path = [&scope](const Total& total) { return total.path == scope.path; };
    const auto existing  = std::find_if(totals_.begin(), totals_.end(), same_path);
    if (existing != totals_.end()) {
        return existing->sum;
    }
    // Not every frame has the same parts. New ones are placed behind the last one with the same parent.
    auto position = totals_.end();
    if (scope.parent != NONE) {
        const std::string inside = frame.scopes[scope.parent].path + '/';
        while (position != totals_.begin() && (position - 1)->path.compare(0, inside.size(), inside) != 0 && (position - 1)->path + '/' != inside) {
            --position;
        }
    }
    Total total;
    total.path      = scope.path;
    total.sum.name  = scope.name;
    total.sum.depth = scope.depth;
    return totals_.insert(position, std::move(total))->sum;
}

void Profiler::publish() {
    entries_.clear();
    for (const Total& total : totals_) {
        ProfileEntry entry = total.sum;
        entry.gpu_milliseconds /= total_frames_;
        entry.cpu_milliseconds /= total_frames_;
        entry.draw_calls /= total_frames_;
        entry.triangles /= total_frames_;
        entries_.push_back(std::move(entry));
    }
    totals_.clear();
    total_frames_   = 0;
    interval_start_ = Clock::now();
}
