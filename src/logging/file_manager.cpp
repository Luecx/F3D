#include "file_manager.h"

namespace logging {

std::shared_ptr<std::ofstream> FileManager::get_file_stream(const std::string& filename) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto                        it = file_streams_.find(filename);
    if (it != file_streams_.end()) {
        return it->second;
    }
    auto stream             = std::make_shared<std::ofstream>(filename, std::ios::app);
    file_streams_[filename] = stream;
    return stream;
}

}    // namespace logging
