#include "medals.h"

#include <cmath>
#include <cstdio>

namespace {

struct Medal {
    const char* name;
    double      time;
};

constexpr Medal MEDALS[] = {{"Gold", 48.0}, {"Silber", 54.0}, {"Bronze", 64.0}};

}    // namespace

std::string medal_for(double time) {
    for (const Medal& medal : MEDALS) {
        if (time <= medal.time) {
            return medal.name;
        }
    }
    return {};
}

std::string medal_table() {
    std::string result;
    for (const Medal& medal : MEDALS) {
        char line[40];
        std::snprintf(line, sizeof(line), "%s%-7s %s", result.empty() ? "" : "\n", medal.name, format_time(medal.time).c_str());
        result += line;
    }
    return result;
}

std::string format_time(double time) {
    const long hundredths = std::lround(std::floor(time * 100.0 + 1e-6));
    char       text[32];
    std::snprintf(text, sizeof(text), "%ld:%02ld.%02ld", hundredths / 6000, hundredths / 100 % 60, hundredths % 100);
    return text;
}
