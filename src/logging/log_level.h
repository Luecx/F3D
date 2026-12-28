#pragma once

namespace logging {

/** @brief Severity of a log message, usable as a bit mask. */
enum LogLevel { INFO = 1 << 0, WARNING = 1 << 1, ERROR = 1 << 2, DEBUG = 1 << 3, ALL = INFO | WARNING | ERROR | DEBUG };

}    // namespace logging
