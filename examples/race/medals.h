#pragma once

#include <string>

/// The medal for a time in seconds or an empty text.
std::string medal_for(double time);

/// All times to beat, one per line.
std::string medal_table();

/// Minutes, seconds and hundredths, such as 0:47.32
std::string format_time(double time);
