#pragma once

#include "file_manager.h"
#include "log_channel.h"
#include "log_level.h"
#include "log_output.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace logging {

/** @brief Routes messages to the outputs of their channel. Configured with a builder interface. */
class Logger {
    public:
    Logger();

    Logger& channel(int channel_id);
    Logger& file_output(const std::string& filename, int levels);
    Logger& cout(int levels);
    Logger& cerr(int levels);
    Logger& timestamp();

    void    log(int channel_id, int level, const std::string& message) const;

    private:
    struct Channel {
        std::vector<std::shared_ptr<LogOutput>> outputs;
    };

    std::string                             format_message(int level, const std::string& message) const;
    std::string                             current_timestamp() const;
    std::string                             level_to_string(int level) const;

    std::map<int, std::shared_ptr<Channel>> channels_;
    bool                                    use_timestamp_;
    int                                     current_channel_;
    std::shared_ptr<FileManager>            file_manager_;
};

}    // namespace logging
