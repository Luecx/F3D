#pragma once

/** @brief The fixed-function state the renderers switch between passes. */
class GLState {
    public:
    static void set_depth_test(bool enabled);
    static void set_depth_write(bool enabled);

    /// Culls back faces. Disabled for double-sided models.
    static void set_face_culling(bool enabled);

    /// Blending of the transparent pass: accumulation adds up, revealage multiplies.
    static void enable_oit_blending();
    static void disable_blending();

    static void set_viewport(int width, int height);
};
