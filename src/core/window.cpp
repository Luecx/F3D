#include "window.h"

#include <string>

#define GLFW_INCLUDE_NONE
#include "../gldata/gl_context.h"
#include "../logging/logging.h"

#include <GLFW/glfw3.h>

namespace {

int  window_count = 0;    // GLFW is shut down together with the last window

void log_glfw_error(int code, const char* description) {
    logging::log(logging::RENDER, logging::ERROR, "GLFW error " + std::to_string(code) + ": " + (description ? description : "unknown"));
}

void* load_gl_function(const char* name) {
    return reinterpret_cast<void*>(glfwGetProcAddress(name));
}

}    // namespace

std::unique_ptr<Window> Window::create(const WindowSettings& settings) {
    glfwSetErrorCallback(log_glfw_error);
    if (window_count == 0 && !glfwInit()) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to initialize GLFW");
        return nullptr;
    }

    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, settings.visible ? GLFW_TRUE : GLFW_FALSE);
    if (settings.use_egl) {
        glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
    }

    GLFWwindow* handle = glfwCreateWindow(settings.width, settings.height, settings.title.c_str(), nullptr, nullptr);
    if (!handle) {
        logging::log(logging::RENDER, logging::ERROR, "Failed to create a window with OpenGL 4.6");
        if (window_count == 0) {
            glfwTerminate();
        }
        return nullptr;
    }
    ++window_count;
    std::unique_ptr<Window> window(new Window(handle));    // the constructor is private

    glfwMakeContextCurrent(handle);
    glfwSwapInterval(settings.vsync ? 1 : 0);
    return GLContext::load(load_gl_function) ? std::move(window) : nullptr;
}

Window::~Window() {
    glfwDestroyWindow(window_);
    if (--window_count == 0) {
        glfwTerminate();
    }
}

bool Window::should_close() const {
    return glfwWindowShouldClose(window_);
}

void Window::swap_buffers() {
    glfwSwapBuffers(window_);
}

void Window::poll_events() {
    glfwPollEvents();
}

void Window::wait_events() {
    glfwWaitEvents();
}

int Window::framebuffer_width() const {
    int width = 0;
    glfwGetFramebufferSize(window_, &width, nullptr);
    return width;
}

int Window::framebuffer_height() const {
    int height = 0;
    glfwGetFramebufferSize(window_, nullptr, &height);
    return height;
}
