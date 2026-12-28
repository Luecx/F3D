#pragma once

#include <cmath>
#include <iostream>

/// Counts failed checks. Every test ends with `return check::result();`.
namespace check {

inline int  failures = 0;

inline void report(bool ok, const char* expression, const char* file, int line) {
    if (!ok) {
        ++failures;
        std::cerr << file << ":" << line << ": failed: " << expression << '\n';
    }
}

inline bool near(float a, float b, float tolerance = 1e-4f) {
    return std::abs(a - b) <= tolerance;
}

inline int result() {
    if (failures == 0) {
        std::cout << "all checks passed\n";
    }
    return failures == 0 ? 0 : 1;
}

constexpr int SKIPPED = 77;

}    // namespace check

#define CHECK(expression) check::report((expression), #expression, __FILE__, __LINE__)
