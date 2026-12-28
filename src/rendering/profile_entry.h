#pragma once

#include <string>

/** @brief Measured cost of one part of a frame, averaged over some frames. */
struct ProfileEntry {
    std::string name;
    int         depth {0};    ///< 0 is the whole frame, 1 a pass, 2 a shader inside of it.
    double      gpu_milliseconds {0.0};
    double      cpu_milliseconds {0.0};    ///< Time to prepare the commands, not to execute them.
    double      draw_calls {0.0};          ///< Only of models.
    double      triangles {0.0};
};
