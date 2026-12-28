#pragma once

#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace logging {

/** @brief Opens every log file once and shares its stream between outputs. */
class FileManager {
    public:
    std::shared_ptr<std::ofstream> get_file_stream(const std::string& filename);

    private:
    std::map<std::string, std::shared_ptr<std::ofstream>> file_streams_;
    std::mutex                                            mutex_;
};

}    // namespace logging
