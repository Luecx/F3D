#pragma once

#include "logger.h"

#include <string>

namespace logging {

/** @brief Replaces the global logger. Call it before the engine starts, it is not synchronised. */
void set_logger(const Logger& logger);

/** @brief Logs through the global logger. By default warnings and errors go to stderr. */
void log(int channel_id, int level, const std::string& message);

}    // namespace logging
