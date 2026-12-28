#pragma once

#include "log_output.h"

#include <mutex>
#include <ostream>

namespace logging {

/** @brief Writes log messages to a stream such as std::cout. Safe to use from several threads. */
class StreamOutput : public LogOutput {
    public:
    StreamOutput(std::ostream& stream, int levels);

    void log(const std::string& message) const override;

    private:
    std::ostream&      stream_;
    mutable std::mutex mutex_;
};

}    // namespace logging
