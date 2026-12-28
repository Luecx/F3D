#pragma once

#include "profile_entry.h"

#include <string>
#include <vector>

/// Lists the results of the Profiler as text for a font whose characters all have the same width.
/// All lines have the same length. Parts that did nothing are left out.
std::string profile_table(const std::vector<ProfileEntry>& entries);
