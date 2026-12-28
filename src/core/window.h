#pragma once

#include "window_settings.h"

#include <memory>

struct GLFWwindow;

/** @brief Window with an OpenGL 4.6 context. All GL objects must be destroyed before it. */
class Window {
    public:
    /// Opens a window and makes its context current. Logs the reason and returns nullptr if that fails.
    static std::unique_ptr<Window> create(const WindowSettings& settings);
    ~Window();

    Window(const Window&)            = delete;
    Window& operator=(const Window&) = delete;

    bool    should_close() const;
    void    swap_buffers();
    void    poll_events();

    /// Blocks until something happens, e.g. while the window is minimised.
    void wait_events();

    /// Size of the drawable area in pixels. Zero while the window is minimised.
    int         framebuffer_width() const;
    int         framebuffer_height() const;

    GLFWwindow* native() const {
        return window_;
    }

    private:
    explicit Window(GLFWwindow* window)
        : window_(window) {}

    GLFWwindow* window_;
};
