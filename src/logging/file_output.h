#pragma once

#include "log_output.h"

#include <fstream>
#include <memory>
#include <mutex>

namespace logging {

/** @brief Writes log messages to a file. Safe to use from several threads. */
class FileOutput : public LogOutput {
    public:
    FileOutput(std::shared_ptr<std::ofstream> file_stream, int levels);

    void log(const std::string& message) const override;

    private:
    std::shared_ptr<std::ofstream> file_stream_;
    mutable std::mutex             mutex_;
};

}    // namespace logging
