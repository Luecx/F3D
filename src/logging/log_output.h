#pragma once

#include <string>

namespace logging {

/** @brief Abstract target for log messages, filtered by a level mask. */
class LogOutput {
    public:
    explicit LogOutput(int levels);
    virtual ~LogOutput() = default;

    bool         should_log(int level) const;

    virtual void log(const std::string& message) const = 0;

    private:
    int levels_;
};

}    // namespace logging
