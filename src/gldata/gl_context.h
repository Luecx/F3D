#pragma once

/**
 * @brief Prepares the OpenGL context that is current on the calling thread.
 *
 * The engine needs OpenGL 4.6 and GL_ARB_bindless_texture.
 */
class GLContext {
    public:
    using ProcLoader = void* (*) (const char* name);

    /// Loads all functions and checks the requirements. Logs the reason and returns false if one is missing.
    static bool load(ProcLoader loader);
};
