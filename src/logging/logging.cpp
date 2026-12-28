#include "logging.h"

namespace logging {

namespace {

    Logger default_logger() {
        Logger logger;
        logger.channel(RENDER).cerr(WARNING | ERROR).channel(RESOURCES).cerr(WARNING | ERROR);
        return logger;
    }

    Logger& global_logger() {
        static Logger logger = default_logger();
        return logger;
    }

}    // namespace

void set_logger(const Logger& logger) {
    global_logger() = logger;
}

void log(int channel_id, int level, const std::string& message) {
    global_logger().log(channel_id, level, message);
}

}    // namespace logging
