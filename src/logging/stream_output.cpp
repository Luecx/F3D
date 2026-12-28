#include "stream_output.h"

namespace logging {

StreamOutput::StreamOutput(std::ostream& stream, int levels)
    : LogOutput(levels)
    , stream_(stream) {}

void StreamOutput::log(const std::string& message) const {
    std::lock_guard<std::mutex> lock(mutex_);
    stream_ << message << std::endl;
}

}    // namespace logging
