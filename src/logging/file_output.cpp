#include "file_output.h"

#include <utility>

namespace logging {

FileOutput::FileOutput(std::shared_ptr<std::ofstream> file_stream, int levels)
    : LogOutput(levels)
    , file_stream_(std::move(file_stream)) {}

void FileOutput::log(const std::string& message) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_ && file_stream_->is_open()) {
        *file_stream_ << message << std::endl;
    }
}

}    // namespace logging
