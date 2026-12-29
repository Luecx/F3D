#pragma once

#include <string>

/** @brief Options for creating a window. */
struct WindowSettings {
    int         width   = 1280;
    int         height  = 720;
    std::string title   = "F3D";
    bool        visible = true;
    bool        vsync   = false;
    bool        use_egl = false;    ///< Creates the context with EGL instead of the system default.
};
