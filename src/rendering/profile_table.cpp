#include "profile_table.h"

#include <cmath>
#include <cstdio>

namespace {

std::string line(const std::string& name, const std::string& gpu, const std::string& cpu, const std::string& draws, const std::string& triangles) {
    char text[96];
    std::snprintf(text, sizeof(text), " %-22.22s %8s %8s %7s %11s ", name.c_str(), gpu.c_str(), cpu.c_str(), draws.c_str(), triangles.c_str());
    return text;
}

std::string milliseconds(double value) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.2f", value);
    return text;
}

/// A whole number with a space between thousands. Nothing for 0, because passes over the whole image draw no models.
std::string count(double value) {
    const long long number = std::llround(value);
    if (number == 0) {
        return "";
    }
    std::string text = std::to_string(number);
    for (int i = static_cast<int>(text.size()) - 3; i > 0; i -= 3) {
        text.insert(static_cast<std::size_t>(i), 1, ' ');
    }
    return text;
}

bool did_nothing(const ProfileEntry& entry) {
    return entry.draw_calls <= 0.0 && entry.gpu_milliseconds < 0.005 && entry.cpu_milliseconds < 0.05;
}

}    // namespace

std::string profile_table(const std::vector<ProfileEntry>& entries) {
    std::string table = line("", "GPU ms", "CPU ms", "Draws", "Triangles");
    for (const ProfileEntry& entry : entries) {
        if (!did_nothing(entry)) {
            const std::string name = std::string(static_cast<std::size_t>(2 * entry.depth), ' ') + entry.name;
            table += '\n' + line(name, milliseconds(entry.gpu_milliseconds), milliseconds(entry.cpu_milliseconds), count(entry.draw_calls), count(entry.triangles));
        }
    }
    return table;
}
