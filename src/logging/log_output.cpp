#include "log_output.h"

namespace logging {

LogOutput::LogOutput(int levels)
    : levels_(levels) {}

bool LogOutput::should_log(int level) const {
    return (levels_ & level) != 0;
}

}    // namespace logging
