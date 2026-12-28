#pragma once

#include "core/window_settings.h"

/// Invisible window for tests that need OpenGL.
inline WindowSettings test_window_settings(int width = 640, int height = 360) {
    WindowSettings settings;
    settings.width   = width;
    settings.height  = height;
    settings.title   = "F3D test";
    settings.visible = false;
    settings.vsync   = false;
    settings.use_egl = F3D_TESTS_USE_EGL != 0;
    return settings;
}
